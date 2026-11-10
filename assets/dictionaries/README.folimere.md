# Bundled Hunspell dictionaries

The unmodified en_US / en_GB .aff and .dic files, README_en_US.txt,
README_en_GB.txt and license.txt were retrieved from:
https://github.com/LibreOffice/dictionaries/tree/4fa94195b8136364dd40bf2b0366a0fe32058899/en

Keep the complete upstream notices with the files. The English dictionaries have their
own terms (see each README, including SCOWL notices and the British LGPL notice);
Hunspell's library license does not replace dictionary licenses. The LGPL 2.1 text is
also provided in third_party/hunspell/COPYING.LESSER and embedded in the application.
No Lightproof scripts, thesaurus, or hyphenation dictionaries are included.

Files are embedded into the executable, then extracted to a worker-owned temporary
directory on first use. Nothing is downloaded at application runtime. Further imports
require UTF-8 .aff/.dic pairs and never overwrite a bundled/installed language code.
