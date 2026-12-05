from pathlib import Path
src=Path('tools/themes')
vendor=(src/'vendor/fflate-0.8.2.js').read_text(encoding='utf-8')
code=(src/'archive.js').read_text(encoding='utf-8-sig')
license=(src/'vendor/fflate-LICENSE.txt').read_text(encoding='utf-8')
javascript='/* fflate 0.8.2\n'+license+'\n*/\n'+vendor+'\n'+code
assert ')openoscjs"' not in javascript
Path('src/esp32c3/main/theme_archive.hpp').write_text('#pragma once\nnamespace openosc::companion::web {\ninline constexpr char ThemeArchive[] = R"openoscjs('+javascript+')openoscjs";\n}\n',encoding='utf-8')
