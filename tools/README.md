# Scripts de `tools/`

Estos scripts generan los recursos propios de PicaSim Falconry: modelos, texturas, imágenes, el icono y las voces. El
juego no los ejecuta; sus resultados ya están en `data/` (y el icono en `resources/`), así que solo hace falta volver a
ejecutarlos para cambiar alguno de esos recursos.

## Requisitos

- **Python 3.9** o posterior.
- **Pillow** (la única dependencia externa):

  ```bash
  python -m pip install -r tools/requirements.txt
  ```

- Para las voces, **Windows** con PowerShell 5.1 y la voz española de Windows «Microsoft Helena Desktop» (u otra voz
  instalada, con `-Voice`).

Todos se ejecutan **desde la raíz del repositorio**, por ejemplo `python tools/generate_rocrow_trees.py`, porque
escriben en rutas relativas a ella. Después de cambiar algo en `data/` conviene comprobar que el juego sigue cargando
todo (por ejemplo, arrancándolo y entrando en los modos de cetrería).

## Halcones

| Script | Qué hace |
|---|---|
| `generate_falcon_model.py` | Escribe el modelo del halcón peregrino, `data/SystemData/Aeroplanes/Falcon/Falcon.ac`: cuerpo, cabeza, alas articuladas en tres partes con plumas sueltas, cola y patas. Con el argumento `gyrfalcon` escribe el del gerifalte (`Gyrfalcon/Gyrfalcon.ac`). No necesita Pillow. |
| `generate_falcon_texture_image.py` | Pinta el atlas de textura del peregrino, `Falcon/Falcon-Feathers.png` (2048 × 1024). Con `gyrfalcon`, el del gerifalte blanco. |
| `falcon_atlas.py` | No se ejecuta: es la distribución del atlas que comparten los dos scripts anteriores. |

## Aviones de FalconryRC

| Script | Qué hace |
|---|---|
| `generate_rocrow_models.py` | Escribe los aviones de cetrería: el ala volante con forma de cuervo (`RocrowCrow`, solo su `Aeroplane.xml` y sus ajustes), la avioneta de ala alta (`RocrowCessna`) y el señuelo que remolca (`RocrowLure`), con sus modelos `.ac`, su física y sus ajustes en `data/SystemSettings/Aeroplane/`. No necesita Pillow. |
| `generate_rocrow_crow.py` | Escribe el modelo del cuervo (`RocrowCrow/Crow.ac`) y su textura de plumas (`Crow-Feathers.png`). |
| `generate_rocrow_feathers.py` | Pinta `data/SystemData/Textures/RocrowFeathers.png`, las plumas y el polvo que salen despedidos cuando el halcón golpea al cuervo. |

## Escenario de FalconryRC

| Script | Qué hace |
|---|---|
| `generate_rocrow_panorama.py` | Crea el panorama `data/SystemData/Panoramas/RocrowMeadow` a partir de `Meadow`, quitando las colinas del horizonte y dejando llano el mapa de alturas más allá de unos 150 m. `Meadow` no se modifica. |
| `generate_rocrow_landing_zone.py` | Pinta `data/SystemData/Textures/RocrowLandingZone.png`, el cuadrado de tierra batida de 100 × 100 m de la pista, con su relieve incorporado. |
| `generate_rocrow_fence.py` | Pinta las texturas del vallado de red (`RocrowFenceNet.png`) y de sus postes (`RocrowFencePost.png`). |
| `generate_rocrow_trees.py` | Pinta el atlas de árboles `data/SystemData/Textures/Trees.png` y su sombra `TreeShadow.png`, sin usar imágenes de terceros. |
| `generate_panorama_detail_texture.py` | Pinta `data/SystemData/Textures/PanoramaDetail.png`, el grano de hierba que se mezcla con el suelo del panorama al verlo con zoom. |

## Introducción (piloto y cetrero)

| Script | Qué hace |
|---|---|
| `generate_munecos.py` | Escribe los dos muñecos de la introducción, `data/SystemData/Objects/Munecos/Cetrero.ac` y `Piloto.ac`, con sus `.xml` de partes articuladas. No necesita Pillow. |
| `generate_munecos_texture.py` | Pinta sus atlas de textura, `Cetrero.png` y `Piloto.png`. |
| `munecos_atlas.py` | No se ejecuta: es la distribución del atlas que comparten los dos scripts anteriores. |

## Menús e icono

| Script | Qué hace |
|---|---|
| `make_start_background.py` | Crea el fondo del menú principal, `data/Menus/StartBackgroundFalconry.jpg`, ensanchando la ilustración original: `python tools/make_start_background.py art/Menu/StartBackgroundFalconry-artwork.jpg`. |
| `generate_falconry_thumbnails.py` | Crea las miniaturas de `data/SystemSettings/Thumbnails/`: la de la avioneta (`RocrowCessna.jpg`, dibujada desde cero) y las de los halcones (`Falcon.jpg`, `Gyrfalcon.jpg`, recortadas de sus retratos). |
| `generate_falconry_icon.py` | Crea el icono del programa y del instalador, `resources/PicaSimFalconry.ico`, a partir del retrato del peregrino. |

La ilustración del menú y los retratos de los halcones se generaron con Google Gemini (ver *Créditos* en el
`README.md` principal); estos scripts solo los recortan o ensanchan.

## Voces

| Script | Qué hace |
|---|---|
| `generate_rocrow_voice.ps1` | Genera un aviso hablado de FalconryRC con la síntesis de voz de Windows (SAPI) como audio PCM de 16 bits, mono, 22 050 Hz y sin cabecera (`.raw`), el formato que espera el juego. Permite corregir la pronunciación de palabras concretas y recortar el silencio. |

Ejemplo:

```powershell
powershell -File tools/generate_rocrow_voice.ps1 -Text "Déjate atrapar" -OutFile "C:\ruta\completa\data\SystemData\Audio\....raw" -TrimSilence
```

Conviene dar `-OutFile` como ruta absoluta. Las voces actuales se hicieron con «Microsoft Helena Desktop», la voz por
defecto; para sustituirlas por otra voz instalada basta con pasar `-Voice "<nombre>"` y volver a generar cada archivo
con el mismo nombre.

## Otros

| Script | Qué hace |
|---|---|
| `generate_asset_manifest.py` | Del proyecto original: crea la lista de archivos de `data/` que usaba la versión de Android para extraerlos del APK. PicaSim Falconry (solo Windows) no lo usa. |
