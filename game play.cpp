#include <windows.h>
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <ctime>
#include <commctrl.h>
#include <windowsx.h>

#pragma comment(lib, "comctl32.lib")

// Global variables
HWND hLoadingWindow;
HWND hLoginWindow;
HWND hHomeWindow;
HWND hAdminWindow;
HWND hLoadingProgressBar;
HWND hGameNameLabel;

// Login window controls
HWND hUsernameEdit;
HWND hPasswordEdit;
HWND hConfirmPasswordEdit;
HWND hLoginButton;
HWND hToggleButton;
HWND hStatusLabel;
HWND hMaleRadio;
HWND hFemaleRadio;

// Home window controls
HWND hWelcomeLabel;
HWND hGamesLabel;
HWND hLogoutButton;

// Game window
HWND hGameWindow;
HWND hGameSettingsLabel;
HWND hGameDifficultyCombo;
HWND hGameStartButton;
HWND hGameBackButton;

// Admin window controls
HWND hAdminListBox;
HWND hBanButton;
HWND hBanHoursEdit;
HWND hUnbanButton;
HWND hAdminLogoutButton;

bool isSignupMode = false;
std::string currentUser = "";
std::string currentUserGender = "Boy";
std::map<std::string, std::pair<std::string, std::string>> users; // username -> (password, gender)
std::map<std::string, time_t> bannedUsers; // username -> ban expiry time

// Button IDs
#define ID_LOGIN_BUTTON 1
#define ID_TOGGLE_BUTTON 3
#define ID_USERNAME_EDIT 4
#define ID_PASSWORD_EDIT 5
#define ID_CONFIRM_PASSWORD_EDIT 6
#define ID_STATUS_LABEL 7

#define ID_PLAY_BUTTON 101
#define ID_PROFILE_BUTTON 102
#define ID_CHAT_BUTTON 103
#define ID_LEADERBOARD_BUTTON 104
#define ID_SETTINGS_BUTTON 105
#define ID_LOGOUT_BUTTON 106
#define ID_WELCOME_LABEL 107

#define ID_LOADING_PROGRESS 200
#define ID_GAME_NAME_LABEL 201
#define ID_LOADING_TIMER 202

#define ID_ADMIN_LISTBOX 300
#define ID_BAN_BUTTON 301
#define ID_BAN_HOURS_EDIT 302
#define ID_UNBAN_BUTTON 303
#define ID_ADMIN_LOGOUT_BUTTON 304
#define ID_GAME_DIFFICULTY_COMBO 400
#define ID_GAME_START_BUTTON 401
#define ID_GAME_BACK_BUTTON 402
#define ID_GAME_SETTINGS_LABEL 403

#define ID_MALE_RADIO 8
#define ID_FEMALE_RADIO 9
#define ID_ADD_FRIEND 500

// Convert string to wstring
std::wstring StringToWString(const std::string& str) {
	if (str.empty()) return std::wstring();
	int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
	std::wstring wstr(size_needed, 0);
	MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstr[0], size_needed);
	return wstr;
}

// Simple password hashing
std::string HashPassword(const std::string& password) {
	std::string hashed = "";
	for (char c : password) {
		hashed += (char)(c + 5);
	}
	return hashed;
}

// Load users from file
void LoadUsers() {
	std::ifstream file("users.txt");
	if (file.is_open()) {
		std::string username, password, gender;
		while (std::getline(file, username) && std::getline(file, password)) {
			if (!std::getline(file, gender)) {
				gender = "Boy";
			}
			users[username] = {password, gender};
		}
		file.close();
	}
}

// Save users to file
void SaveUsers() {
	std::ofstream file("users.txt");
	for (const auto& pair : users) {
		file << pair.first << "\n" << pair.second.first << "\n" << pair.second.second << "\n";
	}
	file.close();
}

// Load bans from file
void LoadBans() {
	std::ifstream file("bans.txt");
	if (file.is_open()) {
		std::string username;
		time_t expiry;
		while (std::getline(file, username)) {
			file >> expiry;
			file.ignore();
			if (expiry > time(NULL)) {
				bannedUsers[username] = expiry;
			}
		}
		file.close();
	}
}

// Save bans to file
void SaveBans() {
	std::ofstream file("bans.txt");
	for (const auto& pair : bannedUsers) {
		if (pair.second > time(NULL)) {
			file << pair.first << "\n" << pair.second << "\n";
		}
	}
	file.close();
}

// Check if user is banned
bool IsBanned(const std::string& username) {
	auto it = bannedUsers.find(username);
	if (it != bannedUsers.end()) {
		if (it->second > time(NULL)) {
			return true;
		}
		else {
			bannedUsers.erase(it);
			SaveBans();
		}
	}
	return false;
}

// Ban user for hours
void BanUser(const std::string& username, int hours) {
	time_t banExpiry = time(NULL) + (hours * 3600);
	bannedUsers[username] = banExpiry;
	SaveBans();
}

// Unban user
void UnbanUser(const std::string& username) {
	bannedUsers.erase(username);
	SaveBans();
}

// Get text from edit control
std::string GetEditText(HWND hEdit) {
	int len = GetWindowTextLengthW(hEdit);
	wchar_t* buffer = new wchar_t[len + 1];
	GetWindowTextW(hEdit, buffer, len + 1);
	std::wstring wresult(buffer);
	delete[] buffer;

	int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wresult[0], (int)wresult.size(), NULL, 0, NULL, NULL);
	std::string result(size_needed, 0);
	WideCharToMultiByte(CP_UTF8, 0, &wresult[0], (int)wresult.size(), &result[0], size_needed, NULL, NULL);
	return result;
}

// Get selected item from listbox
std::string GetSelectedPlayer() {
	HWND hListBox = hAdminListBox;
	int index = SendMessage(hListBox, LB_GETCURSEL, 0, 0);
	if (index != LB_ERR) {
		int len = SendMessage(hListBox, LB_GETTEXTLEN, index, 0);
		wchar_t* buffer = new wchar_t[len + 1];
		SendMessage(hListBox, LB_GETTEXT, index, (LPARAM)buffer);

		std::wstring wselected(buffer);
		delete[] buffer;

		int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wselected[0], (int)wselected.size(), NULL, 0, NULL, NULL);
		std::string selected(size_needed, 0);
		WideCharToMultiByte(CP_UTF8, 0, &wselected[0], (int)wselected.size(), &selected[0], size_needed, NULL, NULL);

		return selected;
	}
	return "";
}

// Clear all input fields
void ClearFields() {
	SetWindowTextW(hUsernameEdit, L"");
	SetWindowTextW(hPasswordEdit, L"");
	SetWindowTextW(hConfirmPasswordEdit, L"");
}

// Set status message
void SetStatus(const char* message) {
	std::wstring wmessage = StringToWString(message);
	SetWindowTextW(hStatusLabel, wmessage.c_str());
}

// Toggle between login and signup
void ToggleMode() {
	isSignupMode = !isSignupMode;
	ClearFields();

	if (isSignupMode) {
		SetWindowTextW(hLoginWindow, L"Sign Up");
		ShowWindow(hConfirmPasswordEdit, SW_SHOW);
		ShowWindow(hMaleRadio, SW_SHOW);
		ShowWindow(hFemaleRadio, SW_SHOW);
		SendMessage(hMaleRadio, BM_SETCHECK, BST_CHECKED, 0);
		SendMessage(hFemaleRadio, BM_SETCHECK, BST_UNCHECKED, 0);
		SetWindowTextW(hLoginButton, L"Sign Up");
		SetWindowTextW(hToggleButton, L"Already have an account? Login");
		SetStatus("Select gender and create account");
	}
	else {
		SetWindowTextW(hLoginWindow, L"Login");
		ShowWindow(hConfirmPasswordEdit, SW_HIDE);
		ShowWindow(hMaleRadio, SW_HIDE);
		ShowWindow(hFemaleRadio, SW_HIDE);
		SetWindowTextW(hLoginButton, L"Login");
		SetWindowTextW(hToggleButton, L"New user? Sign Up");
		SetStatus("Enter your credentials");
	}
}

// Handle login
void HandleLogin() {
	std::string username = GetEditText(hUsernameEdit);
	std::string password = GetEditText(hPasswordEdit);

	if (username.empty() || password.empty()) {
		SetStatus("Please enter both username and password");
		return;
	}

	// Check if banned
	if (IsBanned(username)) {
		SetStatus("This account is banned!");
		return;
	}

	std::string hashedPassword = HashPassword(password);

	// Admin check
	if (username == "GP OWNER" && hashedPassword == HashPassword("voet5bal")) {
		currentUser = username;
		currentUserGender = "Boy";
		ClearFields();
		ShowWindow(hLoginWindow, SW_HIDE);
		ShowWindow(hAdminWindow, SW_SHOW);
		return;
	}

	if (users.find(username) != users.end()) {
		if (users[username].first == hashedPassword) {
			SetStatus("Login successful!");
			currentUser = username;
			currentUserGender = users[username].second;
			ClearFields();
			ShowWindow(hLoginWindow, SW_HIDE);
			ShowWindow(hHomeWindow, SW_SHOW);
		}
		else {
			SetStatus("Invalid password");
		}
	}
	else {
		SetStatus("User not found");
	}
}

// Handle signup
void HandleSignup() {
	std::string username = GetEditText(hUsernameEdit);
	std::string password = GetEditText(hPasswordEdit);
	std::string confirmPassword = GetEditText(hConfirmPasswordEdit);

	if (username.empty() || password.empty() || confirmPassword.empty()) {
		SetStatus("Please fill in all fields");
		return;
	}

	if (password != confirmPassword) {
		SetStatus("Passwords do not match");
		return;
	}

	if (username.length() < 3) {
		SetStatus("Username must be at least 3 characters");
		return;
	}

	if (password.length() < 4) {
		SetStatus("Password must be at least 4 characters");
		return;
	}

	if (users.find(username) != users.end()) {
		SetStatus("User already exists");
		return;
	}

	// Get selected gender
	std::string gender = "Boy";
	if (SendMessage(hFemaleRadio, BM_GETCHECK, 0, 0) == BST_CHECKED) {
		gender = "Girl";
	}

	std::string hashedPassword = HashPassword(password);
	users[username] = {hashedPassword, gender};
	SaveUsers();

	SetStatus("Account created successfully!");
	MessageBoxW(hLoginWindow, L"Account created! Welcome!", L"Success", MB_OK | MB_ICONINFORMATION);

	// Auto-login after signup
	currentUser = username;
	currentUserGender = gender;
	ClearFields();
	ShowWindow(hLoginWindow, SW_HIDE);
	ShowWindow(hHomeWindow, SW_SHOW);
}

// Handle logout
void HandleLogout() {
	currentUser = "";
	ShowWindow(hAdminWindow, SW_HIDE);
	ShowWindow(hHomeWindow, SW_HIDE);
	ShowWindow(hLoginWindow, SW_SHOW);
	isSignupMode = false;
	ToggleMode();
}

// Refresh admin player list
void RefreshPlayerList() {
	SendMessage(hAdminListBox, LB_RESETCONTENT, 0, 0);
	for (const auto& pair : users) {
		std::string playerInfo = pair.first;
		if (IsBanned(pair.first)) {
			playerInfo += " [BANNED]";
		}
		std::wstring wplayerInfo = StringToWString(playerInfo);
		SendMessage(hAdminListBox, LB_ADDSTRING, 0, (LPARAM)wplayerInfo.c_str());
	}
}

// Forward declarations
LRESULT CALLBACK LoadingWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK LoginWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK HomeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK AdminWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK GameSettingsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

// Loading window procedure
LRESULT CALLBACK LoadingWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	static int progressValue = 0;
	static int timerCount = 0;

	switch (msg) {
	case WM_CREATE:
		hGameNameLabel = CreateWindowW(L"STATIC", L"game play",
			WS_VISIBLE | WS_CHILD, 0, 100, 400, 50, hwnd, (HMENU)ID_GAME_NAME_LABEL, NULL, NULL);

		hLoadingProgressBar = CreateWindowW(L"msctls_progress32", L"",
			WS_VISIBLE | WS_CHILD, 50, 180, 300, 30, hwnd, (HMENU)ID_LOADING_PROGRESS, NULL, NULL);

		SendMessage(hLoadingProgressBar, PBM_SETRANGE, 0, MAKELPARAM(0, 150));
		SendMessage(hLoadingProgressBar, PBM_SETSTEP, (WPARAM)1, 0);

		SetTimer(hwnd, ID_LOADING_TIMER, 100, NULL);
		progressValue = 0;
		timerCount = 0;
		break;

	case WM_TIMER:
		if (wParam == ID_LOADING_TIMER) {
			timerCount++;
			progressValue++;
			SendMessage(hLoadingProgressBar, PBM_SETPOS, (WPARAM)progressValue, 0);

			if (timerCount >= 150) {
				KillTimer(hwnd, ID_LOADING_TIMER);
				ShowWindow(hLoadingWindow, SW_HIDE);
				ShowWindow(hLoginWindow, SW_SHOW);
			}
		}
		break;

	case WM_CLOSE:
		KillTimer(hwnd, ID_LOADING_TIMER);
		DestroyWindow(hwnd);
		PostQuitMessage(0);
		break;

	default:
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	return 0;
}

// Login window procedure
LRESULT CALLBACK LoginWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE:
		hUsernameEdit = CreateWindowW(L"EDIT", L"",
			WS_VISIBLE | WS_CHILD | WS_BORDER, 110, 20, 270, 25, hwnd, (HMENU)ID_USERNAME_EDIT, NULL, NULL);

		hPasswordEdit = CreateWindowW(L"EDIT", L"",
			WS_VISIBLE | WS_CHILD | WS_BORDER | ES_PASSWORD, 110, 60, 270, 25, hwnd, (HMENU)ID_PASSWORD_EDIT, NULL, NULL);

		hConfirmPasswordEdit = CreateWindowW(L"EDIT", L"",
			WS_CHILD | WS_BORDER | ES_PASSWORD, 110, 100, 270, 25, hwnd, (HMENU)ID_CONFIRM_PASSWORD_EDIT, NULL, NULL);

		CreateWindowW(L"STATIC", L"Username:",
			WS_VISIBLE | WS_CHILD, 20, 20, 80, 25, hwnd, NULL, NULL, NULL);

		CreateWindowW(L"STATIC", L"Password:",
			WS_VISIBLE | WS_CHILD, 20, 60, 80, 25, hwnd, NULL, NULL, NULL);

		CreateWindowW(L"STATIC", L"Confirm:",
			WS_CHILD, 20, 100, 80, 25, hwnd, NULL, NULL, NULL);

		// Gender selection (hidden on login, shown on signup)
		CreateWindowW(L"STATIC", L"Gender:",
			WS_CHILD, 20, 140, 80, 25, hwnd, NULL, NULL, NULL);

		hMaleRadio = CreateWindowW(L"BUTTON", L"Boy",
			WS_CHILD | BS_AUTORADIOBUTTON, 110, 140, 60, 25, hwnd, (HMENU)ID_MALE_RADIO, NULL, NULL);

		hFemaleRadio = CreateWindowW(L"BUTTON", L"Girl",
			WS_CHILD | BS_AUTORADIOBUTTON, 180, 140, 60, 25, hwnd, (HMENU)ID_FEMALE_RADIO, NULL, NULL);

		hLoginButton = CreateWindowW(L"BUTTON", L"Login",
			WS_VISIBLE | WS_CHILD, 110, 180, 270, 35, hwnd, (HMENU)ID_LOGIN_BUTTON, NULL, NULL);

		hToggleButton = CreateWindowW(L"BUTTON", L"New user? Sign Up",
			WS_VISIBLE | WS_CHILD, 110, 225, 270, 25, hwnd, (HMENU)ID_TOGGLE_BUTTON, NULL, NULL);

		hStatusLabel = CreateWindowW(L"STATIC", L"Enter your credentials",
			WS_VISIBLE | WS_CHILD, 20, 260, 360, 40, hwnd, NULL, NULL, NULL);

		LoadUsers();
		LoadBans();
		break;

	case WM_COMMAND:
		if (LOWORD(wParam) == ID_LOGIN_BUTTON) {
			if (isSignupMode) {
				HandleSignup();
			}
			else {
				HandleLogin();
			}
		}
		else if (LOWORD(wParam) == ID_TOGGLE_BUTTON) {
			ToggleMode();
		}
		break;

	case WM_CLOSE:
		DestroyWindow(hwnd);
		PostQuitMessage(0);
		break;

	default:
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	return 0;
}

// Home window procedure
LRESULT CALLBACK HomeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE:
		// Player name label at TOP LEFT
		hWelcomeLabel = CreateWindowW(L"STATIC", L"",
			WS_VISIBLE | WS_CHILD, 20, 20, 300, 30, hwnd, NULL, NULL, NULL);

		// "GAMES" label at TOP RIGHT
		hGamesLabel = CreateWindowW(L"STATIC", L"GAMES",
			WS_VISIBLE | WS_CHILD, 420, 20, 60, 30, hwnd, NULL, NULL, NULL);

		// Logout button (small, bottom right)
		hLogoutButton = CreateWindowW(L"BUTTON", L"Logout",
			WS_VISIBLE | WS_CHILD, 420, 350, 80, 30, hwnd, (HMENU)ID_LOGOUT_BUTTON, NULL, NULL);

		// Re-add Chat button so players still have access to chat
		CreateWindowW(L"BUTTON", L"Chat",
			WS_VISIBLE | WS_CHILD, 150, 220, 100, 30, hwnd, (HMENU)ID_CHAT_BUTTON, NULL, NULL);

		break;

	case WM_SHOWWINDOW:
		if (wParam) {
			std::wstring welcomeWMsg = StringToWString(currentUser);
			SetWindowTextW(hWelcomeLabel, welcomeWMsg.c_str());
		}
		break;

	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hwnd, &ps);

			// Draw small circular avatar ABOVE username (top left)
			int avatarX = 50;
			int avatarY = 35;
			int avatarSize = 30;

			// Draw circle border
			HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
			HPEN oldPen = (HPEN)SelectObject(hdc, hPen);
			HBRUSH hBrush = CreateSolidBrush(RGB(200, 200, 200));
			HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, hBrush);

			Ellipse(hdc, avatarX - avatarSize, avatarY - avatarSize, avatarX + avatarSize, avatarY + avatarSize);

			// Draw tiny stick figure inside circle
			int centerX = avatarX;
			int centerY = avatarY - 5;

			// Head
			Ellipse(hdc, centerX - 5, centerY - 12, centerX + 5, centerY - 2);

			// Body
			MoveToEx(hdc, centerX, centerY - 2, NULL);
			LineTo(hdc, centerX, centerY + 8);

			// Arms
			MoveToEx(hdc, centerX - 8, centerY + 2, NULL);
			LineTo(hdc, centerX + 8, centerY + 2);

			// Legs
			MoveToEx(hdc, centerX, centerY + 8, NULL);
			LineTo(hdc, centerX - 5, centerY + 15);

			MoveToEx(hdc, centerX, centerY + 8, NULL);
			LineTo(hdc, centerX + 5, centerY + 15);

			// If GIRL, draw hair
			if (currentUserGender == "Girl") {
				MoveToEx(hdc, centerX - 5, centerY - 7, NULL);
				LineTo(hdc, centerX - 7, centerY + 2);

				MoveToEx(hdc, centerX + 5, centerY - 7, NULL);
				LineTo(hdc, centerX + 7, centerY + 2);
			}

			// Draw add-friend badge (filled circle with +) under the username
			int badgeCenterX = 50;
			int badgeCenterY = 105;
			int badgeRadius = 14;

			HBRUSH hBadgeBrush = CreateSolidBrush(RGB(100,149,237)); // cornflower blue
			HPEN hBadgePen = CreatePen(PS_SOLID, 1, RGB(0,0,0));
			HBRUSH oldBadgeBrush = (HBRUSH)SelectObject(hdc, hBadgeBrush);
			HPEN oldBadgePen = (HPEN)SelectObject(hdc, hBadgePen);
			Ellipse(hdc, badgeCenterX - badgeRadius, badgeCenterY - badgeRadius, badgeCenterX + badgeRadius, badgeCenterY + badgeRadius);

			// Draw plus sign
			HPEN hPlus = CreatePen(PS_SOLID, 2, RGB(255,255,255));
			HPEN oldPlus = (HPEN)SelectObject(hdc, hPlus);
			MoveToEx(hdc, badgeCenterX - 6, badgeCenterY, NULL);
			LineTo(hdc, badgeCenterX + 6, badgeCenterY);
			MoveToEx(hdc, badgeCenterX, badgeCenterY - 6, NULL);
			LineTo(hdc, badgeCenterX, badgeCenterY + 6);
			SelectObject(hdc, oldPlus);
			DeleteObject(hPlus);

			SelectObject(hdc, oldBadgeBrush);
			SelectObject(hdc, oldBadgePen);
			DeleteObject(hBadgeBrush);
			DeleteObject(hBadgePen);

			SelectObject(hdc, oldPen);
			SelectObject(hdc, oldBrush);
			DeleteObject(hPen);
			DeleteObject(hBrush);
			EndPaint(hwnd, &ps);
		}
		return 0;

	case WM_DRAWITEM: {
		LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
		if (dis && dis->CtlID == ID_ADD_FRIEND) {
			HDC hdc = dis->hDC;
			RECT rc = dis->rcItem;
			// Draw circular background
			// Draw filled circle with visible color
			HBRUSH hBrushBtn = CreateSolidBrush(RGB(100,149,237)); // cornflower blue
			HPEN hPenBtn = CreatePen(PS_SOLID, 1, RGB(0,0,0));
			HBRUSH oldB = (HBRUSH)SelectObject(hdc, hBrushBtn);
			HPEN oldP = (HPEN)SelectObject(hdc, hPenBtn);
			Ellipse(hdc, rc.left, rc.top, rc.right, rc.bottom);

			// Draw plus sign centered (thicker)
			int cx = (rc.left + rc.right) / 2;
			int cy = (rc.top + rc.bottom) / 2;
			HPEN hPlus = CreatePen(PS_SOLID, 2, RGB(255,255,255));
			HPEN oldPlus = (HPEN)SelectObject(hdc, hPlus);
			MoveToEx(hdc, cx - 6, cy, NULL);
			LineTo(hdc, cx + 6, cy);
			MoveToEx(hdc, cx, cy - 6, NULL);
			LineTo(hdc, cx, cy + 6);

			SelectObject(hdc, oldPlus);
			DeleteObject(hPlus);

			SelectObject(hdc, oldB);
			SelectObject(hdc, oldP);
			DeleteObject(hBrushBtn);
			DeleteObject(hPenBtn);
			return 0;
		}
		break;
	}

	case WM_LBUTTONDOWN: {
		// Check click inside add-friend badge area
		int mx = GET_X_LPARAM(lParam);
		int my = GET_Y_LPARAM(lParam);
		int bx = 50;
		int by = 105;
		int br = 14;
		int dx = mx - bx;
		int dy = my - by;
		if (dx*dx + dy*dy <= br*br) {
			MessageBoxW(hwnd, L"Add friend feature not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
			return 0;
		}
		break;
	}
	case WM_COMMAND:
		if (LOWORD(wParam) == ID_LOGOUT_BUTTON) {
			HandleLogout();
		}
		else if (LOWORD(wParam) == ID_CHAT_BUTTON) {
			MessageBoxW(hwnd, L"Chat section coming soon!", L"Chat", MB_OK | MB_ICONINFORMATION);
		}
		break;

	case WM_CLOSE:
		HandleLogout();
		break;

	default:
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	return 0;
}

// Game Settings window procedure
LRESULT CALLBACK GameSettingsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE:
		hGameSettingsLabel = CreateWindowW(L"STATIC", L"GAME SETTINGS",
			WS_VISIBLE | WS_CHILD, 50, 20, 300, 30, hwnd, NULL, NULL, NULL);

		CreateWindowW(L"STATIC", L"Select Difficulty:",
			WS_VISIBLE | WS_CHILD, 50, 70, 150, 20, hwnd, NULL, NULL, NULL);

		hGameDifficultyCombo = CreateWindowW(L"COMBOBOX", L"",
			WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST, 50, 95, 250, 100, hwnd, (HMENU)ID_GAME_DIFFICULTY_COMBO, NULL, NULL);

		SendMessageW(hGameDifficultyCombo, CB_ADDSTRING, 0, (LPARAM)L"Easy");
		SendMessageW(hGameDifficultyCombo, CB_ADDSTRING, 0, (LPARAM)L"Medium");
		SendMessageW(hGameDifficultyCombo, CB_ADDSTRING, 0, (LPARAM)L"Hard");
		SendMessageW(hGameDifficultyCombo, CB_SETCURSEL, 0, 0);

		hGameStartButton = CreateWindowW(L"BUTTON", L"START GAME",
			WS_VISIBLE | WS_CHILD, 50, 150, 110, 40, hwnd, (HMENU)ID_GAME_START_BUTTON, NULL, NULL);

		hGameBackButton = CreateWindowW(L"BUTTON", L"BACK",
			WS_VISIBLE | WS_CHILD, 190, 150, 110, 40, hwnd, (HMENU)ID_GAME_BACK_BUTTON, NULL, NULL);

		break;

	case WM_COMMAND:
		if (LOWORD(wParam) == ID_GAME_START_BUTTON) {
			int difficulty = SendMessage(hGameDifficultyCombo, CB_GETCURSEL, 0, 0);
			std::string diffStr[] = {"Easy", "Medium", "Hard"};
			std::string msg = "Starting game on " + diffStr[difficulty] + " difficulty!";
			std::wstring wmsg = StringToWString(msg);
			MessageBoxW(hwnd, wmsg.c_str(), L"Game Started", MB_OK | MB_ICONINFORMATION);
		}
		else if (LOWORD(wParam) == ID_GAME_BACK_BUTTON) {
			ShowWindow(hGameWindow, SW_HIDE);
			ShowWindow(hHomeWindow, SW_SHOW);
		}
		break;

	case WM_CLOSE:
		ShowWindow(hGameWindow, SW_HIDE);
		ShowWindow(hHomeWindow, SW_SHOW);
		break;

	default:
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	return 0;
}

// Admin window procedure
LRESULT CALLBACK AdminWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_CREATE:
		CreateWindowW(L"STATIC", L"All Players:",
			WS_VISIBLE | WS_CHILD, 10, 10, 100, 20, hwnd, NULL, NULL, NULL);

		hAdminListBox = CreateWindowW(L"LISTBOX", L"",
			WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL, 10, 35, 300, 150, hwnd, (HMENU)ID_ADMIN_LISTBOX, NULL, NULL);

		CreateWindowW(L"STATIC", L"Ban Hours:",
			WS_VISIBLE | WS_CHILD, 10, 195, 70, 20, hwnd, NULL, NULL, NULL);

		hBanHoursEdit = CreateWindowW(L"EDIT", L"24",
			WS_VISIBLE | WS_CHILD | WS_BORDER, 85, 195, 60, 25, hwnd, (HMENU)ID_BAN_HOURS_EDIT, NULL, NULL);

		hBanButton = CreateWindowW(L"BUTTON", L"BAN",
			WS_VISIBLE | WS_CHILD, 10, 230, 140, 35, hwnd, (HMENU)ID_BAN_BUTTON, NULL, NULL);

		hUnbanButton = CreateWindowW(L"BUTTON", L"UNBAN",
			WS_VISIBLE | WS_CHILD, 160, 230, 140, 35, hwnd, (HMENU)ID_UNBAN_BUTTON, NULL, NULL);

		hAdminLogoutButton = CreateWindowW(L"BUTTON", L"Logout",
			WS_VISIBLE | WS_CHILD, 10, 280, 290, 35, hwnd, (HMENU)ID_ADMIN_LOGOUT_BUTTON, NULL, NULL);

		break;

	case WM_SHOWWINDOW:
		if (wParam) {
			RefreshPlayerList();
		}
		break;

	case WM_COMMAND:
		if (LOWORD(wParam) == ID_BAN_BUTTON) {
			std::string selectedPlayer = GetSelectedPlayer();
			if (selectedPlayer.empty()) {
				MessageBoxW(hwnd, L"Please select a player to ban!", L"Error", MB_OK | MB_ICONERROR);
				return 0;
			}

			std::string hoursStr = GetEditText(hBanHoursEdit);
			int hours = atoi(hoursStr.c_str());
			if (hours <= 0) hours = 24;

			BanUser(selectedPlayer, hours);

			std::string msg = "Player '" + selectedPlayer + "' banned for " + hoursStr + " hours!";
			std::wstring wmsg = StringToWString(msg);
			MessageBoxW(hwnd, wmsg.c_str(), L"Ban Applied", MB_OK | MB_ICONINFORMATION);

			RefreshPlayerList();
		}
		else if (LOWORD(wParam) == ID_UNBAN_BUTTON) {
			std::string selectedPlayer = GetSelectedPlayer();
			if (selectedPlayer.empty()) {
				MessageBoxW(hwnd, L"Please select a player to unban!", L"Error", MB_OK | MB_ICONERROR);
				return 0;
			}

			UnbanUser(selectedPlayer);

			std::string msg = "Player '" + selectedPlayer + "' unbanned!";
			std::wstring wmsg = StringToWString(msg);
			MessageBoxW(hwnd, wmsg.c_str(), L"Ban Removed", MB_OK | MB_ICONINFORMATION);

			RefreshPlayerList();
		}
		else if (LOWORD(wParam) == ID_ADMIN_LOGOUT_BUTTON) {
			HandleLogout();
		}
		break;

	case WM_CLOSE:
		HandleLogout();
		break;

	default:
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	return 0;
}

int main() {
	const wchar_t LOADING_CLASS[] = L"GamePlayLoadingClass";
	const wchar_t LOGIN_CLASS[] = L"GamePlayLoginClass";
	const wchar_t HOME_CLASS[] = L"GamePlayHomeClass";
	const wchar_t ADMIN_CLASS[] = L"GamePlayAdminClass";
	const wchar_t GAME_CLASS[] = L"GamePlayGameClass";

	WNDCLASS loadingWc = {};
	loadingWc.lpfnWndProc = LoadingWndProc;
	loadingWc.lpszClassName = LOADING_CLASS;
	loadingWc.hCursor = LoadCursor(NULL, IDC_ARROW);
	loadingWc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	RegisterClassW(&loadingWc);

	WNDCLASS wc = {};
	wc.lpfnWndProc = LoginWndProc;
	wc.lpszClassName = LOGIN_CLASS;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	RegisterClassW(&wc);

	WNDCLASS homeWc = {};
	homeWc.lpfnWndProc = HomeWndProc;
	homeWc.lpszClassName = HOME_CLASS;
	homeWc.hCursor = LoadCursor(NULL, IDC_ARROW);
	homeWc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
	RegisterClassW(&homeWc);

	WNDCLASS adminWc = {};
	adminWc.lpfnWndProc = AdminWndProc;
	adminWc.lpszClassName = ADMIN_CLASS;
	adminWc.hCursor = LoadCursor(NULL, IDC_ARROW);
	adminWc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	RegisterClassW(&adminWc);

	WNDCLASS gameWc = {};
	gameWc.lpfnWndProc = GameSettingsWndProc;
	gameWc.lpszClassName = GAME_CLASS;
	gameWc.hCursor = LoadCursor(NULL, IDC_ARROW);
	gameWc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	RegisterClassW(&gameWc);

	hLoadingWindow = CreateWindowW(
		LOADING_CLASS,
		L"Game Play - Loading",
		WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_MINIMIZEBOX,
		CW_USEDEFAULT, CW_USEDEFAULT, 400, 350,
		NULL, NULL, NULL, NULL
	);

	hLoginWindow = CreateWindowW(
		LOGIN_CLASS,
		L"Login",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 400, 330,
		NULL, NULL, NULL, NULL
	);

	hHomeWindow = CreateWindowW(
		HOME_CLASS,
		L"Game Play",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 500, 400,
		NULL, NULL, NULL, NULL
	);

	hAdminWindow = CreateWindowW(
		ADMIN_CLASS,
		L"Admin Panel - Player Management",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 330, 350,
		NULL, NULL, NULL, NULL
	);

	hGameWindow = CreateWindowW(
		GAME_CLASS,
		L"Game Settings",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 400, 250,
		NULL, NULL, NULL, NULL
	);

	if (hLoadingWindow == NULL || hLoginWindow == NULL || hHomeWindow == NULL || hAdminWindow == NULL || hGameWindow == NULL) {
		return 0;
	}

	ShowWindow(hLoadingWindow, SW_SHOW);
	ShowWindow(hLoginWindow, SW_HIDE);
	ShowWindow(hHomeWindow, SW_HIDE);
	ShowWindow(hAdminWindow, SW_HIDE);
	ShowWindow(hGameWindow, SW_HIDE);

	MSG msg = {};
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return 0;
}
