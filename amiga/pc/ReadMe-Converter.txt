AmiTESV-Converter
=================

Makes the folder "Data", which AmiTESV needs on the Amiga, from your own Skyrim.
There is no game data in this download.

What you need
- Windows 10 or 11 (64-bit)
- The Elder Scrolls V: Skyrim of 2011 from Steam, up to date and with its three add-ons (Legendary
  Edition). The Special Edition does not work.
- about 25 GB of free space on the drive with this folder
- ffmpeg for music and voices. If it is missing, the converter offers to let Windows install it.

How to use it
1. Unpack the whole ZIP file, best to a short path such as D:\AmiTESV-Converter.
2. Double-click "Start AmiTESV-Converter.bat".
   If Windows says "Windows protected your PC", choose "More info", then "Run anyway". The programs
   are not signed.
3. Answer the questions: the whole game or only Riverwood, and for the whole game, whether you want the
   voices of all other people (2.8 GB). Skyrim is usually found by itself.
4. Wait: about half an hour. You can close the window, the next start goes on where it stopped.
5. Copy the finished folder "Data" into the folder AmiTESV on the Amiga, next to the program.

A new version of the converter
Unpack the new converter over the old folder and start it once more. Only what has changed is made again.
After that, "Data-new-only" holds just the files to replace on the Amiga.

Coming from version 1.1.3a, whose names were German: rename the old folder "AmiTESV-Konverter" to
"AmiTESV-Converter" first, then unpack the new converter over it. At the first start, "Arbeit" becomes
"Work", "Daten" becomes "Data" and "Daten-nur-neue" becomes "Data-new-only".

If something goes wrong
- "Programs are missing in the folder bin": your virus scanner has removed them. Restore them in
  "Windows Security", "Virus & threat protection", "Protection history".
- If a step fails, the message names a file in the folder Work\logs. It says what was wrong.
- You can delete the folder "Work" (about 7 GB) once everything is on the Amiga. The next run then
  starts from the beginning.

The data comes from your Skyrim. It is for you alone, please don't share it.

Based on the converter of OpenSK-Vita (https://github.com/j-w-i/OpenSK-Vita, MIT licence), with corrections
for distant mountains and Ulfric's gag. The licences are in the folder "licenses".
