# Duct Airflow Calculator

CFM, FPM, duct diameter and air-to-cloth ratio for duct stations D1, D2, D3…
with traverse points I1–I5. Works offline. Installs as an app on Windows, Mac,
Android and iPhone from one website. No Play Store needed.

## Files

| File | What it does |
|---|---|
| `index.html` | The whole calculator (screens + formulas) |
| `manifest.webmanifest` | App name, icon and colours, which make it installable |
| `sw.js` | Service worker: offline use and automatic updates |
| `icons/` | App icons |
| `.nojekyll` | Tells GitHub Pages to publish every file as-is |
| `hardware/Duct_Airflow_Meter.ino` | Arduino code for the pitot-tube meter |

---

## Step 1: Put it on GitHub (one time, about 10 minutes)

1. Sign up at **github.com**, or log in. Note your username, e.g. `ramesh123`.
2. Click **+ → New repository**.
   - Repository name: **`ramesh123.github.io`** (your own username + `.github.io`)
   - Choose **Public**, then click **Create repository**.
3. On the new page click **uploading an existing file**.
4. Unzip the package on your PC and drag **everything inside the folder** into the
   browser: `index.html`, `manifest.webmanifest`, `sw.js`, `.nojekyll`,
   `README.md` and the `icons` and `hardware` folders.
5. Click **Commit changes**.
6. Go to **Settings → Pages**. Under *Build and deployment* choose
   **Deploy from a branch → main → / (root) → Save**.
7. Wait 1–2 minutes. Your app is live at **https://ramesh123.github.io/**

## Step 2: Install the app

Open your link and install it on each device:

| Device | How |
|---|---|
| **Windows PC** | Open the link in Chrome or Edge, then click **Install app** on the page (or the install icon at the right of the address bar). It gets a Start-menu and desktop icon. |
| **Mac** | Chrome: same as Windows. Safari (macOS 14+): **File → Add to Dock**. |
| **Android** | Open the link in Chrome, then tap **Install app** on the page (or **⋮ → Add to Home screen → Install**). |
| **iPhone / iPad** | Safari, then **Share → Add to Home Screen**. |

The installed app opens in its own window and works with no internet.

## Step 3 (optional): Android APK file, no Play Store

Use this if you want an `.apk` file to send to colleagues on WhatsApp.

1. Go to **pwabuilder.com**, paste your link (`https://ramesh123.github.io/`), and click **Start**.
2. Click **Package for stores → Android → Generate Package**, then download the zip.
3. Inside the zip you'll find:
   - the **`.apk`** file, which you install on phones;
   - a **signing key** file plus its passwords. **Keep these safe.** You need them
     to make a new APK later, or to publish on the Play Store one day.
   - **`assetlinks.json`**
4. Upload `assetlinks.json` to your repository inside a folder named
   **`.well-known`**. In GitHub: **Add file → Create new file**, type the name
   `.well-known/assetlinks.json`, paste the file's contents, then **Commit**.
   This removes the browser address bar from the APK app.
5. On each phone, open the APK and allow **Install unknown apps** when asked.

The APK loads your GitHub site, so it updates automatically like the others. You
only need a new APK if you change the app's name or icon.

## Step 4: Updating the app

1. In your repository, click `index.html`, then the **pencil ✏️ (Edit)** button.
2. Make your change. Also change the version numbers:
   - in `index.html`: `const APP_VERSION='1.0'` → `'1.1'`
   - in `sw.js`: `const VERSION = 'v1'` → `'v2'`
3. Click **Commit changes**. The site updates in 1–2 minutes.
4. Installed apps on every device pick up the update the next time they're opened
   with internet. If you still see the old version, close the app and open it
   again. The version number shows at the bottom of the app.

Tip: to edit on your PC instead of in the browser, install **GitHub Desktop**.
Then clone the repository, edit the files in any editor, and click **Commit → Push**.

## Formulas

- Area: `A (ft²) = π × (D in ÷ 12)² ÷ 4`
- Airflow: `CFM = FPM × A`
- Pitot: `FPM = 4005 × √VP (in.wg)` at standard air; density-corrected in the app
- Average: mean of velocities, or mean of √VP for pressure readings
- Air-to-cloth: `CFM ÷ cloth ft²`; bag area = π × dia × length × number of bags
- Duct size: `D (in) = 12 × √(4 × CFM ÷ (π × FPM))`
