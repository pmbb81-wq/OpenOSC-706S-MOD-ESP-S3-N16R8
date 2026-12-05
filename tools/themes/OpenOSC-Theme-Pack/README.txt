OpenOSC theme pack (34 themes) - for ZT-703S / ZT-706S running OpenOSC 0.22.15
==============================================================================
Each folder holds one theme: theme.json (the file to use) and preview.png
(scope | multimeter | generator). The device only reads a file named exactly
theme.json, so pick ONE folder at a time.

1. Device: Settings > Files & USB > Recovery / USB files, connect USB (drive "FLASH").
2. Copy the chosen folder's theme.json to  openosc\UI\theme.json  (replace the old one;
   keep a backup of your original).
3. Eject, then on the instrument: Settings > Display > Appearance > Reload theme JSON.
Back to stock: Settings > Display > Appearance > Use built-in theme.

All files use the default "cards" layout and were checked with the OpenOSC theme parser.
To tweak one, open it in OpenOSC-Theme-Studio ("Open theme / project...").
