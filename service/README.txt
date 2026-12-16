OUR OWN MATCH SERVICE (for the short codes like K7Q-M2X)
=======================================================

What it is: the small "introduction" service of cps2recomp (GPL-3.0, src\index.js unchanged). A host asks it
for a code; the friend gives the code; both are told where the other can be reached. No game data goes
through it. It runs on Cloudflare's free plan. We run OUR OWN copy: the launcher never uses the cps2recomp
author's service.

Without it the launcher still works with the long "direct codes".

Put it online (once, about 10 minutes)
--------------------------------------
1. Make a free Cloudflare account: https://dash.cloudflare.com/sign-up
2. Open a terminal in this folder (D:\Dev\Projects\ArcadeRecomp\service) and run:
       npx wrangler login        (a browser page opens: allow it)
       npx wrangler deploy
   The second command prints the address, like
       https://arcade-launcher-online.YOURNAME.workers.dev
3. Write that address as the only line of
       D:\Dev\Projects\ArcadeRecomp\share_files\online_service.txt
   and make the zip again (scripts\neo_make_share.sh, scripts\neo_zip_share.sh).
   On a PC that already has the launcher: put online_service.txt beside arcade-launcher.exe.

Optional, for players whose internet line cannot be reached directly ("strict" lines): a relay.
Cloudflare dashboard > Realtime > TURN > create a key, then in this folder:
       npx wrangler secret put TURN_KEY_ID
       npx wrangler secret put TURN_KEY_API_TOKEN
Free for the first 1,000 GB a month (a relayed match is about 8 MB an hour each way).

Try it on this PC only (needs Node, nothing goes online):
       cd D:\Dev\Projects\ArcadeRecomp\cps2recomp\online
       set PORT=8787 && node dev-service.mjs
   then start the launcher with the environment variable
       ARCADERECOMP_ONLINE_SERVICE=http://127.0.0.1:8787
