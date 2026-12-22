# Quíbar y sus aventuras: Guardianes del Río

Videojuego educativo 3D de kiosco para el Centro de Visitantes Angostura (Colbún S.A.). El visitante corre con Quíbar por tres niveles
(sendero, río Biobío y bosque), esquiva obstáculos, recoge piñas y basura, y aprende sobre la fauna y la flora del sector.
Funciona **sin conexión a internet**, en un solo computador, con partidas de 2 a 3 minutos.

Proyecto de Título, INACAP · Equipo: Cesar Burgos, Ivan Leighton y Javier Manríquez · Docente guía: Jonathan Garrido.

## Tecnología

- Unreal Engine **5.8**, proyecto híbrido **C++ + Blueprints** (código propio en `Source/AI_Unreal_Test`, prefijo `Quibar*`).
- SDL3 3.4.22 (licencia zlib) para mandos que no son XInput, ya incluida en `Source/ThirdParty/SDL3Quibar`.
- Datos curiosos editables en JSON (`Contenidos/`); récords y ajustes de sonido en archivos de guardado locales. No usa base de datos.

## Abrir el proyecto en otro computador

1. Instalar **Unreal Engine 5.8** (Epic Games Launcher) y **Visual Studio** con los componentes del archivo `.vsconfig`
   (en el instalador: Más > Importar configuración).
2. Instalar **Git** y **Git LFS**, y clonar el repositorio. No usar «Download ZIP»: no trae los recursos.

   ```powershell
   git lfs install
   git clone https://github.com/DanuTsuki/quibar-guardianes-del-rio.git
   cd quibar-guardianes-del-rio
   git lfs pull
   ```

3. Abrir `AI_Unreal_Test.uproject` y aceptar la compilación de módulos. La primera apertura compila los *shaders* y tarda varios minutos.
   El mapa de inicio es `/Game/Selector/lvl_selector`.

Los mapas y Blueprints no se pueden combinar: acordar quién edita cada nivel y hacer `git pull` antes de empezar.

## Generar el ejecutable para el kiosco

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
    -project="C:\ruta\quibar-guardianes-del-rio\AI_Unreal_Test.uproject" `
    -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -prereqs -archive `
    -archivedirectory="C:\ruta\quibar-guardianes-del-rio\Saved\EmpaquetadoShipping"
```

El paquete queda en `Saved\EmpaquetadoShipping\Windows\` (unos 724 MB). Se instala copiando esa carpeta al computador del kiosco y ejecutando
una vez `Engine\Extras\Redist\en-us\vc_redist.x64.exe`. La guía para el personal está en `Kiosco\LEEME_Kiosco.txt`.

## Estructura de carpetas

| Carpeta | Contenido |
|---|---|
| `Source/AI_Unreal_Test/` | Código C++ del juego (86 `.cpp` y 91 `.h`) y reglas de compilación |
| `Source/ThirdParty/SDL3Quibar/` | Biblioteca SDL3 precompilada (encabezados, `.lib` y `.dll`) |
| `Content/` | Mapas, Blueprints, materiales, modelos, interfaz y audio |
| `Config/` | Configuración del motor y del juego (mapas a empaquetar, calidad gráfica, entrada) |
| `Contenidos/` | Datos curiosos editables (`contenidos_educativos.json`), sus imágenes y la guía `LEEME.txt` |
| `Kiosco/` | Scripts del kiosco: reapertura automática, respaldo y guía para el personal |
| `SourceArt/` | Arte de origen (audio WAV, imágenes de interfaz y scripts de Python); no se necesita para compilar |
| `Tools/` | Script de apoyo para abrir y compilar el editor |
| `docs/` | Documentación técnica (arquitectura, movimiento, render del kiosco, estado del proyecto) |
| `PLAN_DE_ACCION.md` | Bitácora cronológica del proyecto |

No se incluyen los paquetes de arte `DreamscapeSeries` y `Advanced_Auto_Material` (solo los usaban mapas de prueba antiguos).
`Binaries/`, `Intermediate/`, `Saved/` y `DerivedDataCache/` los genera Unreal y están en `.gitignore`.

## Documentación

- [docs/01_ARQUITECTURA.md](docs/01_ARQUITECTURA.md): proyecto, carpetas, Blueprints y cadena de arranque.
- [docs/04_RENDER_KIOSCO.md](docs/04_RENDER_KIOSCO.md): render, calidad gráfica, rendimiento y empaquetado.
- [docs/06_ESTADO_Y_PENDIENTES.md](docs/06_ESTADO_Y_PENDIENTES.md): qué está hecho y qué falta.
- [PLAN_DE_ACCION.md](PLAN_DE_ACCION.md): bitácora y plan por fases.

El manual técnico de instalación y el documento de modelo de datos de la Evaluación N.º 3 se entregan por separado, como documentos de Word.
