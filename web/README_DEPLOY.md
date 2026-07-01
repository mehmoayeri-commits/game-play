Publish to GitHub Pages and submit to Google Search Console

1) Replace placeholders
- Edit web/index.html: set the canonical <link> href to your final site URL (e.g. https://YourUser.github.io/YourRepo/)
- Edit web/sitemap.xml and web/robots.txt: replace YOUR_USER and YOUR_REPO with your GitHub username and repo name.

2) Create a GitHub repo and push (from project root)
- git init
- git add web
- git commit -m "Add web build"
- git branch -M main
- git remote add origin https://github.com/YourUser/YourRepo.git
- git push -u origin main

3) Enable GitHub Pages
- On GitHub: Repo → Settings → Pages → Source: Branch = main, Folder = / (root) or /docs if you moved files
- Save. GitHub will publish a URL (https://YourUser.github.io/YourRepo/)

4) Verify and submit to Google Search Console
- Go to https://search.google.com/search-console
- Add property: choose URL prefix and enter your published site URL
- Verify ownership: use the HTML file method or DNS method. For HTML method, create the file they give in your repo root and push.
- After verification, go to "Sitemaps" and submit https://YourUser.github.io/YourRepo/sitemap.xml

5) Optional: speed indexing
- In Search Console use URL Inspection → request indexing for the homepage and key pages
- Share the URL on social media or forums

6) Notes
- This web build stores users in localStorage (client-side) — accounts are not shared across different browsers/devices.
- To have shared accounts, you need a backend (Node/Firebase). I can add a simple free-tier backend if you want.

If you want, I can produce the exact git commands you must run from PowerShell and a small script to push only the web folder. Tell me your GitHub username and desired repo name and I will output the commands you can run.