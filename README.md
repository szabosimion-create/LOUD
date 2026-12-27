# Blanto Loud

Hangosabbá teszi az éneket pumpálás nélkül (4x túlmintavételezett lágy vágó).

## Build (GitHub Actions)
1. Hozz létre egy új GitHub repót, és töltsd fel ennek a mappának a teljes tartalmát (a `.github` mappát is).
2. Actions fül -> "Build Blanto Loud" -> várd meg a zöld pipát.
3. Töltsd le a `BlantoLoud-Windows-VST3` artifactot, csomagold ki.
4. A `Blanto Loud.vst3` mappát másold ide: `C:\Program Files\Common Files\VST3`
5. FL Studio: Options -> Manage plugins -> Find installed plugins.

Ha a `.github` mappa nem töltődik fel (rejtett mappa): Add file -> Create new file ->
név: `.github/workflows/build.yml`, és másold bele a fájl tartalmát.

## Kezelés
- LOUD: 0 = változatlan, 100 = +18 dB a vágóba
- EDGE: Soft / Firm / Hard - milyen hirtelen vágja a csúcsokat
- MIX, On
- Advanced: Input, Ceiling, Output, Level Match (azonos hangerőn hallgatod, mit változtat a hangszínen)
