# Getting this onto GitHub

This folder is the full source of your copy: the patched orbisRPC tree plus the
build workflow. Nothing here needs a Linux machine - GitHub builds the payload
and the PKG for you.

1. On GitHub, open the repository you want to use (the empty
   `OrpisRpc-13.04-for-ps4` is fine) and choose **Add file > Upload files**.
2. Drag this folder's contents in (all of it, `.github` included - it is hidden
   in some file pickers). Commit.
3. Open the **Actions** tab, pick **build**, then **Run workflow**.
4. When it finishes, download the `orbisrpc-build` artifact: it holds
   `orbisRPC.elf` and the setup `.pkg`.
5. Put the `.pkg` at the root of a FAT32/exFAT USB stick, install it on the
   console, open **G7eem**, INSTALL / UPDATE, paste your Discord token.

If Actions asks to enable workflows on a fork, enable them; this is your own
repository, so it just runs.

The name, icon and background come from `scripts/gen_brand.py` - edit the
palette or the words there and rebuild to change the look.
