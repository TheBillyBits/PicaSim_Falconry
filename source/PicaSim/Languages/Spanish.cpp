// Spanish translation. Saved as UTF-8 without signature.
// Untranslated strings fall back to English (see InitPicaStrings).

#include "../PicaStrings.h"

void InitStringsES(const char** txt)
{
  txt[PS_OK] = "OK";
  txt[PS_ENABLE] = "Activar";
  txt[PS_REMOVE] = "Quitar";
  txt[PS_DUPLICATE] = "Duplicar";
  txt[PS_CRASHED] = "Averiado"; // Shown in the HUD font too (accents are folded to ASCII there)
  txt[PS_NO] = "No";
  txt[PS_YES] = "Sí";
  txt[PS_INVERT] = "Invertir";
  txt[PS_AUTO] = "Auto";
  txt[PS_GAMEPADDETECTED] = "Mando detectado. Actívalo en los ajustes para usarlo.";
  txt[PS_WHATSNEW] = "¡Bienvenido a PicaSim Falconry!";
  txt[PS_FREEFLY] = "Vuelo libre";
  txt[PS_CHALLENGE] = "Desafío";
  txt[PS_SELECTAEROPLANE] = "Avión";
  txt[PS_SELECTSCENERY] = "Escenario";
  txt[PS_SELECTOPTIONS] = "Selecciona un conjunto de opciones por defecto adecuado";
  txt[PS_SELECTSCENARIO] = "Situación";
  txt[PS_USEDEFAULT] = "Usar por defecto";
  txt[PS_USEDEFAULTPREVIOUS] = "Usar por defecto/anterior";
  txt[PS_BACK] = "Atrás";
  txt[PS_OPTIONS1] = "Opciones 1";
  txt[PS_OPTIONS2] = "Opciones 2";
  txt[PS_AEROPLANE] = "Avión";
  txt[PS_SCENERY] = "Escenario";
  txt[PS_OBJECTS] = "Objetos";
  txt[PS_OBJECTSSETTINGS] = "Ajustes de objetos";
  txt[PS_LIGHTING] = "Iluminación";
  txt[PS_AICONTROLLERS] = "Controladores IA";
  txt[PS_CONTROLLER] = "Emisora";
  txt[PS_JOYSTICK] = "Joystick";
  txt[PS_LOAD] = "Cargar...";
  txt[PS_SAVE] = "Guardar...";
  txt[PS_DELETE] = "Borrar...";
  txt[PS_ADVANCED] = "Avanzado";
  txt[PS_CLEARALLSAVEDSETTINGSANDEXIT] = "Borrar todos los ajustes guardados y salir";
  txt[PS_CONFIRMCLEARALLSETTINGS] = "Esto borrará todos los ajustes guardados y cerrará PicaSim. ¿Seguro?";
  txt[PS_SIMPLE] = "Simple";
  txt[PS_FILENAME] = "Nombre de archivo:";
  txt[PS_LANGUAGESETTINGS] = "Ajustes de idioma";
  txt[PS_CURRENTLANGUAGE] = "Idioma actual";
  txt[PS_CAMERASETTINGS] = "Ajustes de cámara";
  txt[PS_ZOOMVIEW] = "Vista con zoom";
  txt[PS_PLANEONLYINZOOMVIEW] = "Dibujar solo el avión en la vista con zoom";
  txt[PS_SMOKEONLYINMAINVIEW] = "Dibujar humo solo en la vista principal";
  txt[PS_ZOOMVIEWSIZE] = "Tamaño de la vista con zoom";
  txt[PS_GROUNDAUTOZOOM] = "Zoom automático en tierra";
  txt[PS_GROUNDAUTOZOOMSCALE] = "Escala del zoom automático en tierra";
  txt[PS_GROUNDFIELDOFVIEW] = "Campo de visión en tierra";
  txt[PS_GROUNDHORIZONAMOUNT] = "Cantidad de horizonte en tierra";
  txt[PS_GROUNDLAG] = "Retardo de la cámara en tierra";
  txt[PS_GROUNDVIEWFOLLOW] = "Seguir al avión en la vista de tierra";
  txt[PS_GROUNDVIEWYAWOFFSET] = "Desvío de guiñada en la vista de tierra";
  txt[PS_GROUNDVIEWPITCHOFFSET] = "Desvío de cabeceo en la vista de tierra";
  txt[PS_AEROPLANEFIELDOFVIEW] = "Campo de visión del avión";
  txt[PS_WALKABOUTSETTINGS] = "Ajustes de paseo";
  txt[PS_ENABLEWALKABOUTBUTTON] = "Activar botón de paseo";
  txt[PS_ENABLEOBJECTEDITING] = "Activar edición de objetos";
  txt[PS_FORCEALLVISIBLE] = "Hacer visibles al editar";
  txt[PS_RESETOBJECTS] = "Restablecer objetos y recargar escenario";
  txt[PS_OBJECTEDITING] = "Edición de objetos";
  txt[PS_OBJECTEDITINGTEXT] = "PicaSim permite simular y dibujar objetos adicionales, además del terreno y el avión (etc).\n"
"\n"
"En la pestaña Ajustes»Objetos puedes cargar un conjunto de estos objetos; esto se hace automáticamente al cargar una "
"escena. La mayoría de las escenas no incluirán objetos. Sin embargo, algunas escenas panorámicas sí, para representar objetos "
"que no forman parte del suelo.\n"
"\n"
"Si quieres añadir objetos a la escena, puedes activar la edición de objetos en Ajustes»Objetos. Aparecerá un conjunto de "
"botones en pantalla que te permiten crear/borrar objetos, cambiar la selección y modificar sus propiedades. Al moverlos, "
"ten en cuenta que puedes trabajar en el espacio del mundo, relativo a la cámara o relativo al espacio del "
"objeto. Después de crear un conjunto de objetos, ¡no olvides guardarlos!\n"
"\n"
"Puedes configurar algunas propiedades adicionales, como la visibilidad y las sombras, en la pestaña Ajustes»Objetos. Desde allí "
"también puedes forzar que vuelvan a sus posiciones iniciales recargando la escena.";
  txt[PS_OBJECTNUMBER] = "Objeto %d";
  txt[PS_POSITIONX] = "Posición adelante";
  txt[PS_POSITIONY] = "Posición izquierda";
  txt[PS_POSITIONZ] = "Posición arriba";
  txt[PS_COLOURR] = "Color rojo";
  txt[PS_COLOURG] = "Color verde";
  txt[PS_COLOURB] = "Color azul";
  txt[PS_COLOURH] = "Color tono";
  txt[PS_COLOURS] = "Color saturación";
  txt[PS_COLOURV] = "Color brillo";
  txt[PS_POSITION] = "Posición";
  txt[PS_SIZE] = "Tamaño";
  txt[PS_COLOUR] = "Color";
  txt[PS_VISIBLE] = "Visible";
  txt[PS_SHADOW] = "Sombra";
  txt[PS_SETWINDDIRONWALKABOUT] = "Fijar dirección del viento al pasear";
  txt[PS_SIMULATIONSETTINGS] = "Ajustes de simulación";
  txt[PS_TIMESCALE] = "Escala de tiempo";
  txt[PS_PHYSICSACCURACY] = "Precisión de la física";
  txt[PS_CONTROLLERSETTINGS] = "Ajustes de emisora";
  txt[PS_MODE1DESCRIPTION] = "Modo 1: Timón y profundidad a la izquierda, alerones y gas/flaps a la derecha";
  txt[PS_MODE2DESCRIPTION] = "Modo 2: Timón y gas/flaps a la izquierda, alerones y profundidad a la derecha";
  txt[PS_MODE3DESCRIPTION] = "Modo 3: Alerones y gas/flaps a la izquierda, timón y profundidad a la derecha";
  txt[PS_MODE4DESCRIPTION] = "Modo 4: Alerones y profundidad a la izquierda, timón y gas/flaps a la derecha";
  txt[PS_CONTROLLERSIZE] = "Tamaño";
  txt[PS_BRAKESFORWARD] = "Aerofrenos con la palanca adelante";
  txt[PS_USEABSOLUTECONTROLLERTOUCHPOSITION] = "Usar posición táctil absoluta de la emisora";
  txt[PS_STAGGERCONTROLLER] = "Emisora escalonada (para multitáctil parcial)";
  txt[PS_ENABLEELEVATORTRIM] = "Activar compensador de profundidad";
  txt[PS_ELEVATORTRIMSIZE] = "Tamaño del compensador de profundidad";
  txt[PS_SQUARECONTROLLERS] = "Emisoras cuadradas";
  txt[PS_HORIZONTALOFFSETFROMEDGE] = "Desplazamiento horizontal desde el borde";
  txt[PS_VERTICALOFFSETFROMEDGE] = "Desplazamiento vertical desde el borde";
  txt[PS_SHAPEOPACITY] = "Opacidad de la forma";
  txt[PS_STICKOPACITY] = "Opacidad de la palanca";
  txt[PS_STICKCROSS] = "Cruz de la palanca";
  txt[PS_JOYSTICKID] = "ID del joystick";
  txt[PS_JOYSTICKINFO] = "Nota: puede que tengas que reiniciar PicaSim tras conectar o desconectar un joystick/mando.";
  txt[PS_NOJOYSTICK] = "No se ha detectado ningún joystick o no está disponible.";
  txt[PS_AUDIOSETTINGS] = "Ajustes de audio";
  txt[PS_OVERALLVOLUME] = "Volumen general";
  txt[PS_VARIOMETERVOLUME] = "Volumen del variómetro";
  txt[PS_WINDVOLUME] = "Volumen del viento";
  txt[PS_OUTSIDEAEROPLANEVOLUME] = "Volumen fuera del avión";
  txt[PS_INSIDEAEROPLANEVOLUME] = "Volumen dentro del avión";
  txt[PS_ONSCREENDISPLAYSETTINGS] = "Ajustes de información en pantalla";
  txt[PS_WINDARROWSIZE] = "Tamaño de la flecha de viento";
  txt[PS_WINDARROWOPACITY] = "Opacidad de la flecha de viento";
  txt[PS_PAUSEBUTTONSSIZE] = "Tamaño de los botones de pausa";
  txt[PS_PAUSEBUTTONOPACITY] = "Opacidad de los botones de pausa";
  txt[PS_INFORMATIONSETTINGS] = "Ajustes de información";
  txt[PS_MAXMARKERSPERTHERMAL] = "Máx. marcadores por térmica";
  txt[PS_THERMALWINDFIELD] = "Dibujar campo de viento de la térmica";
  txt[PS_GRAPHAIRSPEED] = "Mostrar velocidad del aire (rojo)";
  txt[PS_GRAPHDURATION] = "Duración del gráfico";
  txt[PS_GRAPHALTITUDE] = "Mostrar altitud (turquesa)";
  txt[PS_GRAPHGROUNDSPEED] = "Mostrar velocidad sobre el suelo (verde)";
  txt[PS_GRAPHCLIMBRATE] = "Mostrar régimen de ascenso (azul)";
  txt[PS_GRAPHWINDSPEED] = "Mostrar velocidad del viento (amarillo)";
  txt[PS_GRAPHWINDVERTICALVELOCITY] = "Mostrar velocidad vertical del viento (púrpura)";
  txt[PS_STALLMARKERS] = "Marcadores de pérdida";
  txt[PS_DRAWAEROPLANECOM] = "Dibujar CG del avión";
  txt[PS_GRAPHFPS] = "Mostrar FPS";
  txt[PS_NUMWINDSTREAMERS] = "Núm. de cintas de viento";
  txt[PS_WINDSTREAMERTIME] = "Tiempo de la cinta de viento";
  txt[PS_WINDSTREAMERDELTAZ] = "DeltaZ de la cinta de viento";
  txt[PS_GRAPHICSSETTINGS] = "Ajustes de gráficos";
  txt[PS_GROUNDTERRAINLOD] = "LOD del terreno en tierra";
  txt[PS_AEROPLANETERRAINLOD] = "LOD del terreno en el avión";
  txt[PS_UPDATETERRAINLOD] = "Actualizar LOD del terreno en la vista de tierra";
  txt[PS_COMPONENTS] = "Componentes";
  txt[PS_3DMODEL] = "Modelo 3D";
  txt[PS_BOTH] = "Ambos";
  txt[PS_CONTROLLEDPLANESHADOWS] = "Sombras del avión controlado";
  txt[PS_OTHERSHADOWS] = "Otras sombras";
  txt[PS_PROJECTEDSHADOWDETAIL] = "Detalle de sombra proyectada";
  txt[PS_SHADOWBLURMULTIPLIER] = "Multiplicador de desenfoque de sombra";
  txt[PS_BLOB] = "Mancha";
  txt[PS_PROJECTED] = "Proyectada";
  txt[PS_AEROPLANERENDER] = "Renderizado del avión";
  txt[PS_USE16BIT] = "Usar texturas de 16 bits para ahorrar memoria (requiere reiniciar)";
  txt[PS_SEPARATESPECULAR] = "Cálculo especular separado";
  txt[PS_AMBIENTLIGHTINGSCALE] = "Escala de luz ambiental";
  txt[PS_DIFFUSELIGHTINGSCALE] = "Escala de luz difusa";
  txt[PS_TERRAINTEXTUREDETAIL] = "Detalle de textura del terreno";
  txt[PS_MAXSKYBOXDETAIL] = "Detalle máx. de cielo/panorama";
  txt[PS_ANTIALIASING] = "Antialiasing (MSAA)";
  txt[PS_ANTIALIASING_2X] = "2x";
  txt[PS_ANTIALIASING_4X] = "4x";
  txt[PS_ANTIALIASING_8X] = "8x";
  txt[PS_REQUIRESRESTART] = "Requiere reiniciar";
  txt[PS_MISCSETTINGS] = "Ajustes varios";
  txt[PS_USEBACKBUTTON] = "Usar el botón atrás para salir";
  txt[PS_DRAWLAUNCHMARKER] = "Dibujar marcador de lanzamiento";
  txt[PS_DRAWGROUNDPOSITION] = "Dibujar posición en el suelo";
  txt[PS_SKYGRIDOVERLAY] = "Cuadrícula de cielo";
  txt[PS_SKYGRID_NONE] = "Ninguna";
  txt[PS_SKYGRID_SPHERE] = "Esfera";
  txt[PS_SKYGRID_BOX] = "Caja";
  txt[PS_SKYGRIDALIGNMENT] = "Alineación de la cuadrícula de cielo";
  txt[PS_SKYGRIDDISTANCE] = "Distancia de la cuadrícula de cielo";
  txt[PS_SKYGRIDALIGN_ALONGWIND] = "Con el viento";
  txt[PS_SKYGRIDALIGN_CROSSWIND] = "Cruzado al viento";
  txt[PS_SKYGRIDALIGN_ALONGRUNWAY] = "Con la pista";
  txt[PS_SKYGRIDALIGN_CROSSRUNWAY] = "Cruzado a la pista";
  txt[PS_USEAEROPLANEPREFERREDCONTROLLER] = "Usar la emisora preferida del avión";
  txt[PS_TESTINGDEVELOPERSETTINGS] = "Ajustes de pruebas/desarrollo";
  txt[PS_WIREFRAMETERRAIN] = "Terreno en malla";
  txt[PS_DRAWSUNPOSITION] = "Dibujar posición del sol";
  txt[PS_FREEFLYSETTINGS] = "Ajustes de vuelo libre";
  txt[PS_DISPLAYFLIGHTTIME] = "Mostrar tiempo de vuelo";
  txt[PS_DISPLAYSPEED] = "Mostrar velocidad";
  txt[PS_DISPLAYAIRSPEED] = "Mostrar velocidad del aire";
  txt[PS_DISPLAYMAXSPEED] = "Mostrar velocidad máx.";
  txt[PS_DISPLAYASCENTRATE] = "Mostrar régimen de ascenso";
  txt[PS_DISPLAYALTITUDE] = "Mostrar altitud";
  txt[PS_DISPLAYDISTANCE] = "Mostrar distancia";
  txt[PS_COLOURTEXT] = "Colorear texto según el ascenso";
  txt[PS_TEXTATTOP] = "Texto en la parte superior";
  txt[PS_FREEFLYONSTARTUP] = "Vuelo libre al iniciar";
  txt[PS_ENABLESOCKETCONTROLLER] = "Activar control por socket";
  txt[PS_TEXTBACKGROUNDOPACITY] = "Opacidad del fondo del texto";
  txt[PS_TEXTBACKGROUNDCOLOUR] = "Color del fondo del texto";
  txt[PS_MAXNUMBERAI] = "Número máx. de IA";
  txt[PS_TOOMANYAI] = "Nota: ¡demasiadas IA causarán cierres y lentitud!";
  txt[PS_UNITS] = "Unidades";
  txt[PS_RACESETTINGS] = "Ajustes de carrera/limbo";
  txt[PS_RACEVIBRATIONAMOUNT] = "Cantidad de vibración";
  txt[PS_RACEBEEPVOLUME] = "Volumen del pitido";
  txt[PS_LIMBODIFFICULTY] = "Dificultad del limbo";
  txt[PS_DELETELOCALHIGHSCORES] = "Borrar puntuaciones locales";
  txt[PS_GENERALSETTINGS] = "Ajustes generales";
  txt[PS_COLOURSCHEME] = "Esquema de color";
  txt[PS_COLOUROFFSET] = "Desplazamiento de color";
  txt[PS_BALLAST] = "Lastre";
  txt[PS_BALLASTFWD] = "Lastre adelante";
  txt[PS_BALLASTLEFT] = "Lastre izquierda";
  txt[PS_BALLASTUP] = "Lastre arriba";
  txt[PS_DRAGMULTIPLIER] = "Multiplicador de resistencia";
  txt[PS_SIZEMULTIPLIER] = "Multiplicador de tamaño";
  txt[PS_MASSMULTIPLIER] = "Multiplicador de masa";
  txt[PS_ENGINEMULTIPLIER] = "Multiplicador de motor";
  txt[PS_HASVARIOMETER] = "Tiene variómetro";
  txt[PS_PREFERREDCONTROLLER] = "Emisora preferida";
  txt[PS_SHOWBUTTON1] = "Mostrar botón 1";
  txt[PS_SHOWBUTTON2] = "Mostrar botón 2";
  txt[PS_LAUNCH] = "Lanzamiento";
  txt[PS_HOOKS] = "Ganchos de remolque";
  txt[PS_BUNGEELAUNCH] = "Lanzamiento con goma";
  txt[PS_AEROTOWLAUNCH] = "Lanzamiento con remolque";
  txt[PS_FLATLAUNCHMETHOD] = "Método de lanzamiento (escenarios llanos)";
  txt[PS_HAND] = "A mano";
  txt[PS_BUNGEE] = "Goma";
  txt[PS_AEROTOW] = "Remolque";
  txt[PS_LAUNCHSPEED] = "Velocidad de lanzamiento";
  txt[PS_LAUNCHANGLE] = "Ángulo de lanzamiento hacia arriba";
  txt[PS_LAUNCHUP] = "Lanzamiento arriba";
  txt[PS_LAUNCHFORWARD] = "Lanzamiento adelante";
  txt[PS_LAUNCHLEFT] = "Lanzamiento izquierda";
  txt[PS_LAUNCHOFFSETUP] = "Desplazamiento de lanzamiento arriba";
  txt[PS_RELAUNCHWHENSTATIONARY] = "Relanzar al detenerse";
  txt[PS_CRASHDETECTION] = "Detección de choque";
  txt[PS_CRASHDELTAVELX] = "Delta de velocidad adelante/atrás";
  txt[PS_CRASHDELTAVELY] = "Delta de velocidad lateral";
  txt[PS_CRASHDELTAVELZ] = "Delta de velocidad arriba/abajo";
  txt[PS_CRASHDELTAANGVELX] = "Delta de velocidad de alabeo";
  txt[PS_CRASHDELTAANGVELY] = "Delta de velocidad de cabeceo";
  txt[PS_CRASHDELTAANGVELZ] = "Delta de velocidad de guiñada";
  txt[PS_CRASHSUSPENSIONFORCESCALE] = "Escala de resistencia de la suspensión";
  txt[PS_AIRFRAME] = "Fuselaje";
  txt[PS_UNDERCARRIAGE] = "Tren de aterrizaje";
  txt[PS_PROPELLER] = "Hélice";
  txt[PS_BELLYHOOKOFFSETFORWARD] = "Gancho ventral adelante";
  txt[PS_BELLYHOOKOFFSETUP] = "Gancho ventral arriba";
  txt[PS_NOSEHOOKOFFSETFORWARD] = "Gancho de morro adelante";
  txt[PS_NOSEHOOKOFFSETUP] = "Gancho de morro arriba";
  txt[PS_TAILHOOKOFFSETFORWARD] = "Gancho de cola adelante";
  txt[PS_TAILHOOKOFFSETUP] = "Gancho de cola arriba";
  txt[PS_MAXBUNGEELENGTH] = "Longitud máx. de la goma";
  txt[PS_MAXBUNGEEACCEL] = "Aceleración máx. de la goma";
  txt[PS_TUGPLANE] = "Avión remolcador";
  txt[PS_TUGSIZESCALE] = "Escala de tamaño del remolcador";
  txt[PS_TUGMASSSCALE] = "Escala de masa del remolcador";
  txt[PS_TUGENGINESCALE] = "Escala de motor del remolcador";
  txt[PS_TUGMAXCLIMBSLOPE] = "Pendiente máx. de ascenso del remolcador";
  txt[PS_TUGTARGETSPEED] = "Velocidad objetivo del remolcador";
  txt[PS_AEROTOWROPELENGTH] = "Longitud de la cuerda de remolque";
  txt[PS_AEROTOWROPESTRENGTH] = "Resistencia de la cuerda de remolque";
  txt[PS_AEROTOWROPEMASSSCALE] = "Escala de masa de la cuerda de remolque";
  txt[PS_AEROTOWROPEDRAGSCALE] = "Escala de resistencia de la cuerda de remolque";
  txt[PS_AEROTOWHEIGHT] = "Altura máx. del remolque";
  txt[PS_AEROTOWCIRCUITSIZE] = "Tamaño del circuito de remolque";
  txt[PS_TETHERING] = "Amarre (vuelo circular)";
  txt[PS_TETHERLINES] = "Número de cables";
  txt[PS_TETHERREQUIRESTENSION] = "Requerir tensión para controlar";
  txt[PS_TETHERPHYSICSOFFSETFORWARD] = "Desplazamiento físico adelante";
  txt[PS_TETHERPHYSICSOFFSETLEFT] = "Desplazamiento físico izquierda";
  txt[PS_TETHERPHYSICSOFFSETUP] = "Desplazamiento físico arriba";
  txt[PS_TETHERVISUALOFFSETFORWARD] = "Desplazamiento visual adelante";
  txt[PS_TETHERVISUALOFFSETLEFT] = "Desplazamiento visual izquierda";
  txt[PS_TETHERVISUALOFFSETUP] = "Desplazamiento visual arriba";
  txt[PS_TETHERDISTANCELEFT] = "Distancia del cable a la izquierda";
  txt[PS_TETHERCOLOURR] = "Color del cable: rojo";
  txt[PS_TETHERCOLOURG] = "Color del cable: verde";
  txt[PS_TETHERCOLOURB] = "Color del cable: azul";
  txt[PS_TETHERCOLOURA] = "Color del cable: opacidad";
  txt[PS_CHASECAMERA] = "Cámara de seguimiento";
  txt[PS_CAMERATARGETPOSFWD] = "Desvío del objetivo adelante";
  txt[PS_CAMERATARGETPOSUP] = "Desvío del objetivo arriba";
  txt[PS_DISTANCE] = "Distancia";
  txt[PS_HEIGHT] = "Altura";
  txt[PS_VERTICALVELFRAC] = "Frac. de vel. vertical";
  txt[PS_FLEXIBILITY] = "Flexibilidad";
  txt[PS_COCKPITCAMERA] = "Cámara de cabina";
  txt[PS_PITCH] = "Cabeceo";
  txt[PS_ENABLEDEBUGDRAW] = "Activar dibujo de depuración";
  txt[PS_CANTOW] = "Puede remolcar";
  txt[PS_MAXAI] = "El número máx. de controladores IA es %d (ver pestaña Opciones 2)";
  txt[PS_ADDNEWAICONTROLLER] = "Añadir nuevo controlador IA";
  txt[PS_REMOVEAICONTROLLERS] = "Quitar todos los controladores IA";
  txt[PS_LAUNCHSEPARATIONDISTANCE] = "Distancia de separación en el lanzamiento";
  txt[PS_INCLUDEINCAMERAVIEWS] = "Activar cámaras";
  txt[PS_CREATEMAXNUMCONTROLLERS] = "Crear máx. controladores IA";
  txt[PS_LAUNCHDIRECTION] = "Dirección de lanzamiento";
  txt[PS_RANDOMCOLOUROFFSET] = "Desplazamiento de color aleatorio";
  txt[PS_AICONTROLLER] = "Controlador IA";
  txt[PS_AINAVIGATION] = "Navegación IA";
  txt[PS_PLANETYPE] = "Tipo de avión";
  txt[PS_USER] = "Usuario";
  txt[PS_ALL] = "Todos";
  txt[PS_GLIDER] = "Planeador";
  txt[PS_GLIDERS] = "Planeadores";
  txt[PS_POWERED] = "Motorizados";
  txt[PS_HELI] = "Helicóptero";
  txt[PS_CONTROLLINE] = "Vuelo circular";
  txt[PS_PANORAMIC] = "Panorámico";
  txt[PS_3D] = "3D";
  txt[PS_ALLOWAICONTROL] = "Permitir control por IA";
  txt[PS_WAYPOINTTOLERANCE] = "Tolerancia del punto de ruta";
  txt[PS_MINSPEED] = "Velocidad mín.";
  txt[PS_CRUISESPEED] = "Velocidad de crucero";
  txt[PS_MAXBANKANGLE] = "Ángulo de alabeo máx.";
  txt[PS_BANKANGLEPERHEADINGCHANGE] = "Ángulo de alabeo por rumbo";
  txt[PS_SPEEDPERALTITUDECHANGE] = "Velocidad por altitud";
  txt[PS_GLIDESLOPEPEREXCESSSPEED] = "Pendiente de planeo por exceso de velocidad";
  txt[PS_PITCHPERROLLANGLE] = "Cabeceo por ángulo de alabeo";
  txt[PS_HEADINGCHANGEFORNOSLOPE] = "Cambio de rumbo sin pendiente";
  txt[PS_MAXPITCHCONTROL] = "Control de cabeceo máx.";
  txt[PS_MAXROLLCONTROL] = "Control de alabeo máx.";
  txt[PS_CONTROLPERROLLANGLE] = "Control por ángulo de alabeo";
  txt[PS_PITCHCONTROLPERGLIDESLOPE] = "Control de cabeceo por pendiente de planeo";
  txt[PS_ROLLTIMESCALE] = "Escala de tiempo de alabeo";
  txt[PS_PITCHTIMESCALE] = "Escala de tiempo de cabeceo";
  txt[PS_MINALTITUDE] = "Altitud mín.";
  txt[PS_SLOPEMINUPWINDDISTANCE] = "Ladera: distancia mín. a barlovento";
  txt[PS_SLOPEMAXUPWINDDISTANCE] = "Ladera: distancia máx. a barlovento";
  txt[PS_SLOPEMINLEFTDISTANCE] = "Ladera: distancia mín. a la izquierda";
  txt[PS_SLOPEMAXLEFTDISTANCE] = "Ladera: distancia máx. a la izquierda";
  txt[PS_SLOPEMINUPDISTANCE] = "Ladera: distancia mín. hacia arriba";
  txt[PS_SLOPEMAXUPDISTANCE] = "Ladera: distancia máx. hacia arriba";
  txt[PS_SLOPEMAXWAYPOINTTIME] = "Ladera: tiempo máx. por punto de ruta";
  txt[PS_FLATMAXDISTANCE] = "Llano: distancia máx.";
  txt[PS_FLATMAXWAYPOINTTIME] = "Llano: tiempo máx. por punto de ruta";
  txt[PS_INFO] = "Info";
  txt[PS_CURRENTPOSITION] = "Posición actual";
  txt[PS_MASS] = "Masa";
  txt[PS_INERTIA] = "Inercia";
  txt[PS_WINGAREA] = "Superficie alar";
  txt[PS_EXTENTS] = "Dimensiones";
  txt[PS_WINDSETTINGS] = "Ajustes de viento";
  txt[PS_WINDSPEED] = "Velocidad del viento";
  txt[PS_WINDBEARING] = "Dirección del viento";
  txt[PS_CANNOTMODIFYSCENERY] = "No se puede modificar el escenario durante una carrera";
  txt[PS_ALLOWBUNGEE] = "Permitir lanzamiento con goma o remolque";
  txt[PS_WINDGUSTTIME] = "Escala de tiempo de las ráfagas";
  txt[PS_WINDGUSTFRACTION] = "Fracción de ráfaga";
  txt[PS_WINDGUSTANGLE] = "Ángulo de ráfaga";
  txt[PS_TURBULENCEAMOUNT] = "Cantidad de turbulencia";
  txt[PS_SURFACETURBULENCEAMOUNT] = "Turbulencia superficial";
  txt[PS_SHEARTURBULENCEAMOUNT] = "Turbulencia por cizalladura";
  txt[PS_WINDLIFTSMOOTHING] = "Suavizado de la sustentación del viento";
  txt[PS_VERTICALWINDDECAYDISTANCE] = "Altura de decaimiento del viento vertical";
  txt[PS_SEPARATIONTENDENCY] = "Tendencia a la separación";
  txt[PS_ROTORTENDENCY] = "Tendencia al rotor";
  txt[PS_DEADAIRTURBULENCE] = "Turbulencia de aire muerto";
  txt[PS_BOUNDARYLAYERDEPTH] = "Espesor de la capa límite";
  txt[PS_THERMALSETTINGS] = "Ajustes de térmicas (ver también iluminación)";
  txt[PS_DENSITY] = "Densidad";
  txt[PS_RANGE] = "Alcance";
  txt[PS_LIFESPAN] = "Duración";
  txt[PS_DEPTH] = "Profundidad";
  txt[PS_CORERADIUS] = "Radio del núcleo";
  txt[PS_DOWNDRAFTEXTENT] = "Extensión de la corriente descendente";
  txt[PS_UPDRAFTSPEED] = "Velocidad de la corriente ascendente";
  txt[PS_ASCENTRATE] = "Régimen de ascenso";
  txt[PS_THERMALEXPANSIONOVERLIFESPAN] = "Expansión durante la duración";
  txt[PS_RUNWAY] = "Pista";
  txt[PS_RUNWAYTYPE] = "Tipo de pista";
  txt[PS_CIRCLE] = "Círculo";
  txt[PS_RUNWAYX] = "Posición X";
  txt[PS_RUNWAYY] = "Posición Y";
  txt[PS_RUNWAYHEIGHT] = "Altura";
  txt[PS_RUNWAYANGLE] = "Ángulo";
  txt[PS_RUNWAYLENGTH] = "Longitud/radio";
  txt[PS_RUNWAYWIDTH] = "Anchura";
  txt[PS_SURFACESETTINGS] = "Ajustes de superficie";
  txt[PS_SURFACEROUGHNESS] = "Rugosidad";
  txt[PS_SURFACEFRICTION] = "Fricción";
  txt[PS_RANDOMTERRAINSETTINGS] = "Ajustes de terreno aleatorio";
  txt[PS_RANDOMSEED] = "Semilla aleatoria";
  txt[PS_DISPLACEMENTHEIGHT] = "Altura de desplazamiento";
  txt[PS_SMOOTHNESS] = "Suavidad";
  txt[PS_EDGEHEIGHT] = "Altura del borde";
  txt[PS_UPWARDSBIAS] = "Sesgo hacia arriba";
  txt[PS_FILTERITERATIONS] = "Iteraciones del filtro";
  txt[PS_DRAWPLAIN] = "Dibujar llanura/agua";
  txt[PS_COLLIDEWITHPLAIN] = "Colisionar con llanura/agua";
  txt[PS_PLAININNERRADIUS] = "Radio interior de la llanura";
  txt[PS_PLAINFOGDISTANCE] = "Distancia de niebla de la llanura";
  txt[PS_PLAINHEIGHT] = "Altura de la llanura";
  txt[PS_TERRAINSIZE] = "Tamaño del terreno";
  txt[PS_COASTENHANCEMENT] = "Mejora de LOD en la costa";
  txt[PS_TERRAINDETAIL] = "Detalle del terreno";
  txt[PS_RIDGETERRAINSETTINGS] = "Ajustes de terreno de cresta";
  txt[PS_MAXHEIGHTFRACTION] = "Fracción de altura máx.";
  txt[PS_WIDTH] = "Anchura";
  txt[PS_HEIGHTOFFSET] = "Desplazamiento de altura";
  txt[PS_HORIZONTALVARIATION] = "Variación horizontal";
  txt[PS_HORIZONTALWAVELENGTH] = "Longitud de onda horizontal";
  txt[PS_VERTICALVARIATION] = "Fracción de variación vertical";
  txt[PS_PANORAMA3DSETTINGS] = "Ajustes de panorama 3D";
  txt[PS_HEIGHTFIELDSETTINGS] = "Ajustes del mapa de alturas";
  txt[PS_MINHEIGHT] = "Altura mín.";
  txt[PS_MAXHEIGHT] = "Altura máx.";
  txt[PS_AISCENERY] = "Escenario para IA";
  txt[PS_SCENETYPE] = "Tipo de escena";
  txt[PS_FLAT] = "Llano";
  txt[PS_SLOPE] = "Ladera";
  txt[PS_CURRENTVIEWPOSITION] = "Posición de vista actual";
  txt[PS_NOLIGHTINGSETTINGS] = "No hay ajustes de iluminación porque el terreno es un panorama";
  txt[PS_SUNBEARING] = "Dirección del sol";
  txt[PS_THERMALACTIVITY] = "Actividad térmica";
  txt[PS_TERRAINDARKNESS] = "Oscuridad del terreno";
  txt[PS_CONTROLLERSEESETTINGS] = "Ver también los ajustes adicionales de emisora en Opciones";
  txt[PS_CROSS] = "Cruz";
  txt[PS_BOX] = "Caja";
  txt[PS_CROSSANDBOX] = "Cruz y caja";
  txt[PS_STYLE] = "Estilo";
  txt[PS_CONTROLLERMODE] = "Modo de emisora";
  txt[PS_TREATTHROTTLEASBRAKES] = "Usar la palanca de gas como frenos";
  txt[PS_RESETALTSETTINGONLAUNCH] = "Restablecer configuración al lanzar";
  txt[PS_NUMCONFIGURATIONS] = "Número de configuraciones";
  txt[PS_TILTHORIZONTAL] = "Inclinación horizontal";
  txt[PS_TILTVERTICAL] = "Inclinación vertical";
  txt[PS_ARROWSHORIZONTAL] = "Flechas horizontales";
  txt[PS_ARROWSVERTICAL] = "Flechas verticales";
  txt[PS_ROLLSTICK] = "Palanca de alabeo";
  txt[PS_PITCHSTICK] = "Palanca de cabeceo";
  txt[PS_YAWSTICK] = "Palanca de guiñada";
  txt[PS_SPEEDSTICK] = "Palanca de gas";
  txt[PS_CONSTANT] = "Constante";
  txt[PS_BUTTON0] = "Botón 1";
  txt[PS_BUTTON1] = "Botón 2";
  txt[PS_BUTTON2] = "Botón 3";
  txt[PS_BUTTON0TOGGLE] = "Botón 1 (interruptor)";
  txt[PS_BUTTON1TOGGLE] = "Botón 2 (interruptor)";
  txt[PS_BUTTON2TOGGLE] = "Botón 3 (interruptor)";
  txt[PS_MIXES] = "Mezclas";
  txt[PS_ELEVATORTOFLAPS] = "Profundidad a flaps";
  txt[PS_AILERONTORUDDER] = "Alerón a timón";
  txt[PS_FLAPSTOELEVATOR] = "Flaps a profundidad";
  txt[PS_BRAKESTOELEVATOR] = "Frenos/gas a profundidad";
  txt[PS_RUDDERTOELEVATOR] = "Timón a profundidad";
  txt[PS_RUDDERTOAILERON] = "Timón a alerón";
  txt[PS_RATESBUTTON] = "Botón de recorridos";
  txt[PS_RATESCYCLEBUTTON] = "Botón de ciclo de recorridos";
  txt[PS_RELAUNCHBUTTON] = "Botón de relanzar";
  txt[PS_CAMERABUTTON] = "Botón de punto de vista";
  txt[PS_PAUSEPLAYBUTTON] = "Botón de pausa/reanudar";
  txt[PS_NONE] = "Ninguno";
  txt[PS_CONTROLSOURCES] = "Fuentes de control";
  txt[PS_AILERONS] = "Alerones/timón";
  txt[PS_ELEVATOR] = "Profundidad";
  txt[PS_RUDDER] = "Timón";
  txt[PS_THROTTLE] = "Gas/flaps/frenos";
  txt[PS_LOOKYAW] = "Mirar guiñada";
  txt[PS_LOOKPITCH] = "Mirar cabeceo";
  txt[PS_AUX1] = "Aux 1";
  txt[PS_SMOKE1] = "Humo 1";
  txt[PS_SMOKE2] = "Humo 2";
  txt[PS_HOOK] = "Gancho";
  txt[PS_VELFWD] = "Velocidad adelante";
  txt[PS_VELLEFT] = "Velocidad izquierda";
  txt[PS_VELUP] = "Velocidad arriba";
  txt[PS_MAXPARTICLES] = "Núm. máx. de partículas";
  txt[PS_CHANNELFOROPACITY] = "Canal para la opacidad";
  txt[PS_MINOPACITY] = "Opacidad mín.";
  txt[PS_MAXOPACITY] = "Opacidad máx.";
  txt[PS_CHANNELFORRATE] = "Canal para la tasa";
  txt[PS_MINRATE] = "Tasa mín.";
  txt[PS_MAXRATE] = "Tasa máx.";
  txt[PS_INITIALSIZE] = "Tamaño inicial";
  txt[PS_FINALSIZE] = "Tamaño final";
  txt[PS_DAMPINGTIME] = "Tiempo de amortiguación";
  txt[PS_JITTER] = "Variación aleatoria";
  txt[PS_ENGINEWASH] = "Cantidad de estela del motor";
  txt[PS_HUECYCLEFREQ] = "Frecuencia del ciclo de tono";
  txt[PS_SETTINGSFORCONTROLLER] = "Ajustes de la configuración de emisora %d: %s";
  txt[PS_TRIMSETTINGS] = "Ajustes de compensadores";
  txt[PS_NOSIMPLESETTINGS] = "No hay ajustes simples disponibles";
  txt[PS_TRIM] = "Compensador";
  txt[PS_SCALE] = "Escala";
  txt[PS_CLAMPING] = "Limitación";
  txt[PS_EXPONENTIAL] = "Exponencial";
  txt[PS_SPRING] = "Muelle";
  txt[PS_POSITIVE] = "Positivo";
  txt[PS_NEGATIVE] = "Negativo";
  txt[PS_ROLLSTICKMOVEMENT] = "Movimiento de la palanca de alabeo";
  txt[PS_PITCHSTICKMOVEMENT] = "Movimiento de la palanca de cabeceo";
  txt[PS_YAWSTICKMOVEMENT] = "Movimiento de la palanca de guiñada";
  txt[PS_SPEEDSTICKMOVEMENT] = "Movimiento de la palanca de gas";
  txt[PS_ACCELEROMETERROLLMOVEMENT] = "Acelerómetro: movimiento de alabeo";
  txt[PS_ACCELEROMETERROLL] = "Alabeo del acelerómetro";
  txt[PS_ACCELEROMETERPITCHMOVEMENT] = "Acelerómetro: movimiento de cabeceo";
  txt[PS_ACCELEROMETERPITCH] = "Cabeceo del acelerómetro";
  txt[PS_TILTROLLSENSITIVITY] = "Sensibilidad de alabeo por inclinación";
  txt[PS_TILTPITCHSENSITIVITY] = "Sensibilidad de cabeceo por inclinación";
  txt[PS_TILTNEUTRALANGLE] = "Ángulo neutro de inclinación";
  txt[PS_NOJOYSTICKWITHID] = "No hay ningún joystick con este ID";
  txt[PS_ENABLEJOYSTICK] = "Activar joystick";
  txt[PS_ADJUSTFORCIRCULARSTICKMOVEMENT] = "Ajustar para movimiento circular de la palanca";
  txt[PS_EXTERNALJOYSTICKSETTINGS] = "Ajustes de joystick externo";
  txt[PS_JOYSTICKLABEL] = "Joystick %d: Entrada = %5.2f Salida = %5.2f";
  txt[PS_JOYSTICKBUTTONLABEL] = "Botón de joystick %d: Entrada = %5.2f Salida = %d";
  txt[PS_SCALEPOSITIVE] = "Escala de entrada +";
  txt[PS_SCALENEGATIVE] = "Escala de entrada -";
  txt[PS_OFFSET] = "Desplazamiento de entrada";
  txt[PS_MAPTO] = "Asignar a";
  txt[PS_PRESSWHENCENTRED] = "Pulsar al centrar";
  txt[PS_PRESSWHENLEFTORDOWN] = "Pulsar a la izquierda o abajo";
  txt[PS_PRESSWHENRIGHTORUP] = "Pulsar a la derecha o arriba";
  txt[PS_DEADZONE] = "Zona muerta";
  txt[PS_CLEARJOYSTICKSETTINGS] = "Borrar ajustes del joystick";
  txt[PS_CALIBRATEJOYSTICK] = "Iniciar calibración del joystick (Windows)";
  txt[PS_LOADOPTIONS] = "Cargar opciones";
  txt[PS_SAVEOPTIONS] = "Guardar opciones";
  txt[PS_DELETEOPTIONS] = "Borrar opciones";
  txt[PS_LOADSCENERY] = "Cargar escenario";
  txt[PS_SAVESCENERY] = "Guardar escenario";
  txt[PS_DELETESCENERY] = "Borrar escenario";
  txt[PS_LOADOBJECTS] = "Cargar objetos";
  txt[PS_SAVEOBJECTS] = "Guardar objetos";
  txt[PS_DELETEOBJECTS] = "Borrar objetos";
  txt[PS_LOADLIGHTING] = "Cargar iluminación";
  txt[PS_SAVELIGHTING] = "Guardar iluminación";
  txt[PS_DELETELIGHTING] = "Borrar iluminación";
  txt[PS_LOADCONTROLLER] = "Cargar emisora";
  txt[PS_SAVECONTROLLER] = "Guardar emisora";
  txt[PS_DELETECONTROLLER] = "Borrar emisora";
  txt[PS_LOADJOYSTICK] = "Cargar joystick";
  txt[PS_SAVEJOYSTICK] = "Guardar joystick";
  txt[PS_DELETEJOYSTICK] = "Borrar joystick";
  txt[PS_LOADAEROPLANE] = "Cargar avión";
  txt[PS_SAVEAEROPLANE] = "Guardar avión";
  txt[PS_DELETEAEROPLANE] = "Borrar avión";
  txt[PS_LOADAICONTROLLERS] = "Cargar controladores IA";
  txt[PS_SAVEAICONTROLLERS] = "Guardar controladores IA";
  txt[PS_DELETEAICONTROLLERS] = "Borrar controladores IA";
  txt[PS_SELECTPANORAMA] = "Seleccionar panorama";
  txt[PS_SELECTTERRAINFILE] = "Seleccionar archivo de terreno";
  txt[PS_SELECTPREFERREDCONTROLLER] = "Seleccionar emisora preferida";
  txt[PS_SELECTOBJECTSSETTINGS] = "Seleccionar ajustes de objetos";
  txt[PS_SUMMARY] = "Resumen";
  txt[PS_NOOBJECTS] = "No hay objetos cargados (aparte del terreno, etc.). Puedes cargar un conjunto de objetos estáticos y dinámicos, "
    "asegurándote de que sean adecuados para la escena actual. Al activar la edición de objetos puedes "
    "crear los tuyos; consulta la ayuda y la página web de PicaSim para más información.";
  txt[PS_OBJECTSTOTAL] = "Número total de objetos:";
  txt[PS_OBJECTSSTATICVISIBLE] = "Número de estáticos visibles:";
  txt[PS_OBJECTSSTATICINVISIBLE] = "Número de estáticos invisibles:";
  txt[PS_OBJECTSDYNAMICVISIBLE] = "Número de dinámicos visibles:";
  txt[PS_ABOUT] = "Acerca de";
  txt[PS_WEBSITE] = "Sitio web";
  txt[PS_FLYING] = "Volar";
  txt[PS_SETTINGS] = "Ajustes";
  txt[PS_RACES] = "Desafíos";
  txt[PS_TIPS] = "Consejos";
  txt[PS_KEYBOARD] = "Teclado";
  txt[PS_CREDITS] = "Créditos";
  txt[PS_LICENCE] = "Licencia";
  txt[PS_VERSIONS] = "Versiones";
  txt[PS_ABOUTPAIDTEXT] = "PicaSim es un simulador de aviones radiocontrol. Por ahora está pensado para ayudarte a aprender "
"a volar y a mejorar tu habilidad en el vuelo de ladera: volar planeadores aprovechando la sustentación del viento al "
"subir y pasar sobre las colinas.\n"
"\n"
"Si nunca has volado un modelo de avión, es probable que te estrelles las primeras veces (¡o más!) "
"que lo intentes. No pasa nada: es mejor estrellarse en el simulador que con un modelo caro en el que "
"has invertido mucho tiempo construyéndolo o ajustándolo.\n"
"\n"
"PicaSim puede ayudarte a aprender tres habilidades:\n"
"\n"
"1. Usar las palancas de la emisora para controlar el avión.\n"
"2. Evaluar dónde encontrar sustentación en las laderas de vuelo.\n"
"3. Controlar el avión incluso cuando vuela directamente hacia ti.\n"
"\n"
"Además, los usuarios con más experiencia pueden usar PicaSim para practicar acrobacia, o "
"simplemente disfrutar volando cuando no hay viento.\n"
"\n"
"Tengo muchos planes para ampliar y mejorar PicaSim: incluir aviones motorizados, más modelos para "
"los aviones, vuelo en red, aviones controlados por IA, etc. El pequeño precio de compra se usará para "
"ayudarme a hacerlo, ¡y se agradece mucho!\n";
  txt[PS_HOWTOFLYTEXT] = "Lo primero es visitar el sitio web (enlace abajo) y ver el breve vídeo \"Cómo volar\". \n"
"\n"
"Cuando el simulador arranca está en pausa. El botón de la esquina superior derecha lo reanuda, "
"y el planeador sale volando contra el viento. Tienes que usar el joystick/emisora en pantalla de "
"la esquina inferior derecha para controlarlo, igual que la palanca derecha de una "
"emisora de radiocontrol (configurada en Modo 2). Cuando te estrelles, usa el botón atrás de tu "
"dispositivo para reiniciar el planeador, o pon el simulador en pausa, pulsa el botón de 'rebobinar' y reanúdalo.\n"
"\n"
"Cuando domines los controles básicos, tienes que maniobrar el planeador para que se mantenga en "
"la zona de sustentación que crea el viento al subir y pasar sobre la colina. La mejor manera de hacerlo (al "
"principio) es volar recto durante tres o cuatro segundos, luego girar a la izquierda y volar paralelo a la colina "
"durante unos diez segundos. Después da la vuelta y regresa una distancia similar pasando por el punto de vista, manteniéndote "
"paralelo a la colina y a una altura parecida a la del punto de vista.\n"
"\n"
"Si las cosas ocurren demasiado rápido, puedes probar a ralentizar el tiempo en el panel Ajustes»Opciones. Recuerda "
"volver a ponerlo en 1.0 cuando le hayas cogido el truco: ¡en la vida real no existe este ajuste!\n"
"\n"
"Si no usas uno de los escenarios panorámicos, también puedes cambiar el punto de vista al interior del avión "
"(el botón del 'ojo' en pausa, o el botón de 'buscar' "
"de tu dispositivo). Así puedes explorar el terreno, ganando sustentación donde puedas para intentar cruzar zonas "
"donde el viento/la colina no dan sustentación. Usa la flecha de viento para ver en qué dirección sopla el viento "
"y, por tanto, dónde es probable encontrar sustentación.\n"
"\n"
"Si el terreno es esencialmente llano, estará configurado para permitir térmicas, y los planeadores tendrán "
"un lanzamiento con torno/goma. Tendrás que observar con atención el movimiento del planeador para detectar dónde están "
"las térmicas. Si te resulta difícil, activa los marcadores de térmicas en las opciones: mostrarán pájaros volando "
"en el núcleo de las térmicas. Recuerda "
"que las térmicas serán más fuertes sobre tierra que sobre el agua, y también más fuertes en las laderas orientadas al sol.\n"
"\n"
"Muchos aviones usarán la segunda palanca para controlar el timón. Los movimientos arriba/abajo controlarán el gas, los flaps "
"o los aerofrenos (según corresponda); mira cómo se mueven las superficies de control para comprobarlo.\n"
"\n"
"Visita el sitio web de abajo para ver algunos vídeos que muestran cómo volar: requiere práctica, ¡igual que con un "
"avión de radiocontrol real!";
  txt[PS_HOWTOCONFIGURETEXT] = "Puedes acceder a los ajustes de PicaSim desde el menú de inicio o con uno de los botones en pausa.\n"
"\n"
"Los ajustes se dividen en bloques: opciones generales, el avión, el escenario/terreno, la iluminación "
"y la configuración de la emisora. Por defecto no puedes tocar los ajustes individuales detallados de la mayoría de ellos, "
"pero sí cargar bloques de configuración predefinidos. Esto te permite cambiar rápidamente de avión o de terreno, por ejemplo.\n"
"\n"
"Si activas los 'Ajustes avanzados' de cada sección podrás modificar muchos más ajustes, ¡que pueden resultar un poco "
"abrumadores! Con el tiempo habrá información sobre estos ajustes, pero por ahora es seguro modificar los valores, "
"ya que siempre puedes recargarlos con uno de los ajustes predefinidos.\n"
"\n"
"Puedes guardar tus ajustes predefinidos; se guardan en la tarjeta de memoria/área de datos de tu dispositivo. Si tienes problemas con "
"PicaSim tras cambiar los ajustes, puede valer la pena recargar cada sección por turnos justo después de iniciar PicaSim.\n"
"\n"
"Si 'Paseo' está activado en las opciones, también tendrás un botón de 'paseo' en pausa. Te permite usar la "
"emisora para caminar por el terreno y encontrar un nuevo sitio desde el que volar. Por defecto la dirección del viento se "
"ajusta automáticamente en este modo (de forma que sopla directamente hacia la cámara).\n"
"\n"
"Con los escenarios panorámicos no es posible cambiar el punto de vista, por lo que el modo de paseo está desactivado.";
  txt[PS_HOWTORACETEXT] = "La mayoría de los modos de desafío/carrera consisten en volar lo más rápido posible entre puntos de control. El siguiente punto de control al que debes dirigirte "
"aparece resaltado en color y además lo señala la flecha blanca de la parte inferior de la pantalla.\n"
"\n"
"Hay distintos tipos de puntos de control: en las carreras estilo F3F, donde hay que dar varias vueltas de ida y vuelta, "
"debes pasar junto al punto de control, a barlovento de él. En la carrera de campo a través solo tienes que acercarte al punto de control (aunque "
"puedes ir a la altura que quieras). En la carrera Flatland vuelas entre dos puertas: la puerta activa a barlovento es verde y la "
"de sotavento es roja.\n"
"\n"
"También hay modos de duración, donde el objetivo es seguir volando el mayor tiempo posible aprovechando las térmicas. Los modos "
"Limbo requieren pasar por debajo de la puerta tantas veces como sea posible (¡en la dirección correcta!) en un tiempo dado. La puerta se puede "
"bajar en Ajustes»Opciones 2, lo que lo hace más difícil, ¡pero da más puntos!\n";
  txt[PS_TIPSTEXT] = "Aquí tienes algunos consejos para aprovechar PicaSim al máximo:\n"
"\n"
"• Recuerda que es un simulador de aviones radiocontrol: el enfoque principal es el control realista, con el \"piloto\" de pie en "
"el suelo. Aprender a volar es una habilidad que requiere práctica; busca ayuda en el sitio web de abajo.\n"
"\n"
"• Experimenta con los ajustes, sobre todo si eres piloto de R/C y tienes preferencias. Si lo estropeas, justo después de "
"iniciar PicaSim entra en ajustes y carga un ajuste predefinido de las secciones correspondientes.\n"
"\n"
"• Si tienes algún problema o sugerencia, escribe a cetreria_mant_2026@outlook.com\n"
"\n"
"• Los panoramas se pueden mostrar con detalle \"normal\" y \"máximo\"; merece la pena probar el nivel de detalle mayor, aunque si "
"PicaSim se cierra al cargar escenarios panorámicos, prueba a reducir el detalle en Ajustes»Opciones 1.\n"
"\n"
"• Los aviones controlados por IA se configuran en dos sitios. Ajustes»Opciones 2 te permite fijar el número máximo de aviones IA "
"que ejecutará tu dispositivo. Ajustes»Controladores IA te permite configurar qué aviones se cargarán realmente.\n";
  txt[PS_KEYBOARDTEXT] = "Si tienes teclado, hay algunos atajos:\n"
"\n"
"[r] - Relanzar\n"
"[p] - Activar/desactivar pausa\n"
"[c] - Cambia entre las vistas de cámara\n"
"[z] - Activa/desactiva la vista con zoom\n"
"[Mayús derecha] - Pulsa el botón de \"recorridos\", si está disponible\n"
"[s] - Guarda una captura de pantalla en el área de datos del usuario\n"
"[t] - Activa/desactiva la cámara lenta\n"
"[m] - Entra en modo paseo (si está activado)\n"
"[Teclas de flecha] - Se pueden asignar para controlar el avión\n"
"[Teclado numérico] - Mueve el avión (en pausa). Usa Ctrl para rotar\n"
"[F11]/[Alt+Intro]/[F] - Activa/desactiva la pantalla completa\n"
"[=] y [-] - Acercar y alejar\n"
"[1] y [2] - Activan/desactivan los botones (normalmente usados para el humo)\n"
"\n"
"Hay algunos atajos adicionales para desarrolladores:\n"
"\n"
"[l] - Fuerza la recarga del avión\n"
"[u] - Activa/desactiva la interfaz\n"
"[k] - Alterna la vista entre normal y física\n"
"[g] - Muestra la posición del CG y la caja equivalente (para momentos de inercia)\n"
"[7] y [8] - Disminuyen/aumentan el número de cintas de viento\n"
"[0] y [9] - Recorren los perfiles aerodinámicos y los datos de las gráficas\n";
  txt[PS_JOYSTICKSETUPTEXT] = "PicaSim admite joysticks/mandos USB externos en Android 3.0 y superior, y en Windows. En dispositivos Android "
"esto requerirá un conector USB OTG (On The Go), y tu dispositivo deberá admitirlo, así que compruébalo antes. "
"Si la pestaña de joystick aparece en los menús de ajustes, hay buenas probabilidades de que tu dispositivo admita mandos USB externos, "
"¡pero no está garantizado!\n"
"\n"
"El mando externo debe estar conectado antes de ejecutar PicaSim y, en Windows, se recomienda calibrar el joystick con "
"el botón \"calibrar\" de Ajustes»Joystick.\n"
"\n"
"Si tu joystick se detecta y se selecciona en Ajustes»Joystick, tendrás que asignar las entradas físicas a los controles que reconoce PicaSim. "
"Para ello se identifica qué eje del joystick corresponde a cada control de entrada, y después hay botones que pulsar cuando la palanca está "
"en el centro, a la izquierda o abajo, y a la derecha o arriba. Luego puedes comprobar que los movimientos de la palanca se asignan a las salidas correctas. "
"Este procedimiento es igual en Windows y Android; visita el sitio web de abajo para ver un vídeo que lo describe con más detalle.";
  txt[PS_CREDITSTEXT] = "PicaSim fue escrito por Danny Chapman.\n\n\n"
"Con agradecimiento a:\n\n"
"Heidi y Hazel por su paciencia\n\n"
"Heidi, Jenne, André y Sylvain por las traducciones\n\n"
"Bullet physics\n\n"
"TinyXML\n\n"
"SDL\n\n"
"OpenAL\n\n"
"Detlef Jacobi por Litermonthalle Nalbach\n\n"
"Algunos sonidos de www.freesfx.co.uk y soundjay\n\n"
"Texturas de seamless-pixels.blogspot.co.uk/\n\n"
"Greg Zaal y Jarod Guest por Qwantani Moon\n\n"
"Todos los que han ayudado con las pruebas y el reporte de errores\n\n"
"Modelos de aviones aportados por:\n\n"
"Mark Cassidy (Phase 6, F18)\n\n"
"Jim Sekol (Banana, Discus, Genie)\n\n"
"rrcdoug2000 (Alas delta)\n\n"
"Steve Lange (Le Fish, The Plank, Weasel)\n\n"
"Julian Kent (Jart)\n\n"
"Alexander Monell (Kato)\n\n"
"Markus Golec (Spirit26)\n\n"
"Igor Burger y Tatyana Uzunova (texturas del Max Bee)\n\n"
"Richard West (Bedlam)\n\n"
"Danny Chapman (Magpie, Jet, Canard, Trainer, Extra3D, etc.)\n\n"
"\n"
"Ten en cuenta que, aunque he intentado configurar los modelos para que vuelen de forma realista, no afirmo que "
"realmente lo consigan. La única forma de comprobarlo es salir a volar el avión real, "
"¡cosa que te animo a hacer!";
  txt[PS_LICENCETEXT] = "PicaSim tiene Copyright (c) 2026 Danny Chapman y se distribuye "
"bajo la licencia PolyForm Noncommercial 1.0.0.";
  txt[PS_TIPS1] = "Para aprender a volar, consulta el menú de ayuda";
  txt[PS_TIPS2] = "Usa controles suaves: con movimientos pequeños la mayoría de los aviones casi vuelan solos";
  txt[PS_TIPS3] = "Usa el botón de la esquina al volar para cambiar entre los modos normal/acrobático/térmico, etc. (cuando estén disponibles)";
  txt[PS_TIPS4] = "La cámara se puede configurar para seguir al avión, etc., en escenas 3D: usa el botón del 'ojo' en pausa";
  txt[PS_TIPS5] = "En FalconryRC, mantén al halcón cerca sin dejar que te atrape antes de la fase final: así se ganan puntos";
  txt[PS_TIPS6] = "Cambia entre el modo 1 y el 2, etc., en las opciones";
  txt[PS_TIPS7] = "Envía tus comentarios sobre PicaSim Falconry a cetreria_mant_2026@outlook.com";
  txt[PS_TIPS8] = "Si la tasa de imágenes es baja, prueba a cargar un ajuste de calidad inferior en las opciones y/o a reducir la calidad de la física";
  txt[PS_TIPS9] = "En dispositivos móviles prueba a usar el acelerómetro cargando un ajuste predefinido adecuado en Ajustes»Emisora";
  txt[PS_TIPS10] = "Añadir lastre a los planeadores aumenta su capacidad de penetrar en el viento, a costa de descender más rápido";
  txt[PS_TIPS11] = "Activa el modo 'paseo' en escenas 3D y usa el botón de caminar en pausa para mover el punto de lanzamiento y la dirección del viento";
  txt[PS_TIPS12] = "Los halcones que giran indican zonas de térmica, pero en realidad es mejor fijarse en que la punta del ala o el morro del planeador se levanten";
  txt[PS_TIPS13] = "¡Volar aviones R/C reales es aún más divertido!";
  txt[PS_TIPS14] = "Informa de los problemas de PicaSim Falconry en la página de Issues de su repositorio de GitHub o en cetreria_mant_2026@outlook.com";
  txt[PS_TIPS15] = "En las modalidades de cetrería, pulsa ESPACIO para saltar la introducción";
  txt[PS_TIPS16] = "Añade aviones controlados por IA en Ajustes»Controladores IA. Limita el número máximo en Ajustes»Opciones 2";
  txt[PS_LOADING] = "Cargando...";
  txt[PS_RACETIP] = "%s\n\nLa flecha blanca señala el siguiente punto de control.";
  txt[PS_LIMBOTIP] = "%s\n\nAjusta la dificultad/multiplicador de puntuación en Ajustes»Opciones 2";
  txt[PS_DURATIONTIP] = "%s\n\nBusca térmicas y aterriza cerca del punto de lanzamiento.";
  txt[PS_TRAINERGLIDERTIP] = "Pulsa el botón de reproducir para lanzar y el botón de pausa/rebobinar para reiniciar. "
    "Usa los controles de la esquina inferior para controlar la profundidad y el timón, volando el planeador en la sustentación delante de la colina.\n"
    "Usa el botón de ayuda de arriba para más información, o la ayuda/sitio web del menú principal para consejos sobre cómo volar si te cuesta mantenerte en el aire.";
  txt[PS_TRAINERPOWEREDTIP] = "Pulsa el botón de reproducir para lanzar y el botón de pausa/rebobinar para reiniciar. "
    "Usa los controles de la esquina inferior derecha para controlar la profundidad y los alerones. Los controles de la izquierda son para el gas y el timón.\n"
    "Usa el botón de ayuda de arriba para más información, o la ayuda/sitio web del menú principal para consejos sobre cómo volar si te cuesta mantenerte en el aire.";
  txt[PS_SELECTRACE] = "Seleccionar desafío";
  txt[PS_PREV] = "Ant.";
  txt[PS_NEXT] = "Sig.";
  txt[PS_QUITANDHELP] = "Salir y ayuda";
  txt[PS_CAMERAANDSETTINGS] = "Cámara y ajustes";
  txt[PS_RESETANDPLAY] = "Reiniciar y reproducir/pausa";
  txt[PS_THROTTLEANDRUDDER] = "Gas/flaps y timón";
  txt[PS_WINDDIRECTION] = "Dirección del viento";
  txt[PS_AILERONSANDELEVATOR] = "Alerones y profundidad";
  txt[PS_FLYINGINFO] = "Volar";
  txt[PS_QUITANDHELPTEXT] = "En pausa, pulsa X para volver al menú principal y pulsa ? para obtener esta ayuda. \n\nAl volar, algunos aviones tienen botones que sirven para cambiar entre configuraciones de la emisora (p. ej. flaps arriba/abajo) y para soltar el cable de remolque/torno.";
  txt[PS_CAMERAANDSETTINGSTEXT] = "En pausa, el engranaje te permite acceder a los ajustes. \n\nEl ojo (solo disponible en entornos 3D) te permite cambiar la cámara/punto de vista.";
  txt[PS_RESETANDPLAYTEXT] = "Pulsa los botones de reproducir/pausa para iniciar y detener la simulación. \n\nUsa la flecha de rebobinar junto a ellos para relanzar. \n\nLos botones opcionales 1 y 2 son para el humo.";
  txt[PS_THROTTLEANDRUDDERTEXT] = "Según el tipo de avión, mueve la emisora a izquierda/derecha para controlar el timón y arriba/abajo para controlar el gas o los frenos. \n\nLos planeadores de dos canales no tendrán este control.";
  txt[PS_WINDDIRECTIONTEXT] = "Si hay algo de viento, la flecha azul muestra su dirección. \n\nPuede que también haya algunos números con información básica de vuelo, como velocidad y altura.";
  txt[PS_AILERONSANDELEVATORTEXT] = "Por defecto, mueve la emisora a izquierda/derecha para controlar los alerones (giro) y arriba/abajo para controlar la profundidad (descender/subir). \n\nPilotos R/C: el modo de la emisora se puede cambiar en el panel Ajustes»Opciones.";
  txt[PS_FLYINGINFOTEXT] = "Aprender a volar requiere tiempo y esfuerzo, igual que con un avión R/C real. \n\nPara más ayuda, usa el botón de ayuda del menú principal.";
  txt[PS_VRHEADSET] = "Gafas VR";
  txt[PS_ENABLEVRMODE] = "Activar modo VR";
  txt[PS_HEADSET] = "Gafas";
  txt[PS_NOTHING] = "Nada";
  txt[PS_LEFTEYE] = "Ojo izquierdo";
  txt[PS_RIGHTEYE] = "Ojo derecho";
  txt[PS_BOTHEYES] = "Ambos ojos";
  txt[PS_BOTHEYESCROSSED] = "Ojos cruzados";
  txt[PS_NORMALVIEW] = "Vista normal";
  txt[PS_VRDESKTOP] = "Escritorio VR";
  txt[PS_VRANTIALIASING] = "Antialiasing VR";
  txt[PS_NONEUSEDEFAULT] = "Ninguno (usar por defecto)";
  txt[PS_VRAUDIO] = "Audio VR";
  txt[PS_STATUS] = "Estado";
  txt[PS_VRNOTAVAILABLE] = "VR no disponible: no se ha detectado ningún visor";
  txt[PS_VRPANORAMADEPTH] = "Profundidad del panorama VR";
  txt[PS_VRPANORAMAEXTENSION] = "Extensión del panorama VR";
  txt[PS_VROVERLAYDISTANCE] = "Distancia de la superposición VR";
  txt[PS_VROVERLAYSCALE] = "Escala de la superposición VR";
  txt[PS_VRUISCALE] = "Escala del menú VR";
  txt[PS_MIRROR_TEXT] = "Gafas VR en uso";
  txt[PS_MIRROR_SETTINGS] = "Reflejar la pantalla VR en Ajustes";
  txt[PS_ORIENTATION] = "Orientación";
  txt[PS_SMOKESOURCE] = "Fuente de humo %d";
  txt[PS_NAME] = "Nombre";
  txt[PS_BUTTONMAPPINGS] = "Asignación de botones";
  txt[PS_USERFILES] = "Archivos de usuario:";
  txt[PS_NOFILESFOUND] = "No se han encontrado archivos";
  txt[PS_FAILEDTOLOADENVIRONMENT] = "No se pudo cargar el entorno: carga uno de los escenarios predefinidos e inténtalo de nuevo";
  txt[PS_ROCROWWIN] = "¡Has ganado!";
  txt[PS_ROCROWWINTEXT] = "Tiempo total: %.1f segundos.";
  txt[PS_ROCROWLOSE] = "Has perdido";
  txt[PS_ROCROWLOSETEXT] = "Tiempo total: %.1f segundos.";
  txt[PS_ROCROWEVADE] = "¡Esquiva al halcón!";
  txt[PS_ROCROWRANKING] = "Mejores tiempos";
  txt[PS_ROCROWNORANKING] = "Todavía no hay tiempos: ¡gana el desafío para marcar el primero!";
  txt[PS_ROCROWNEWRECORD] = "¡Nuevo récord: puesto %d en los mejores tiempos!\n\nEscribe tu nombre:";
  txt[PS_ROCROWNOTINRANKING] = "Esta vez no ha bastado para entrar en los mejores tiempos.";
  txt[PS_ROCROWDEFAULTNAME] = "Piloto";
  txt[PS_ROCROWTIME] = "Tiempo";
  txt[PS_ROCROWPHASECLIMB] = "Halcón a 120 m";
  txt[PS_ROCROWPHASEDIVE] = "Picado a 30 m";
  txt[PS_ROCROWPHASEEVADE] = "Esquiva al halcón";
  txt[PS_ROCROWPHASECAPTURE] = "Déjate atrapar";
  txt[PS_ROCROWLANDINSIDE] = "DENTRO";
  txt[PS_ROCROWLANDOUTSIDE] = "FUERA";
  txt[PS_ROCROWSKIPINTRO] = "ESPACIO o toca la pantalla: saltar la intro";
  txt[PS_ROCROWZONE] = "PISTA";
  txt[PS_ROCROWHIT] = "¡GOLPE!";
  txt[PS_FALCONRY] = "Cetrería";
  txt[PS_SELECTFALCONRY] = "Elige modalidad de cetrería";
  txt[PS_FALCONRYRC] = "FalconryRC";
  txt[PS_FALCONRYRCINFO] = "Un halcón caza tu avión: sube con él, pica y esquívalo, y al final déjate atrapar sobre la pista o, tras un golpe, déjate caer dentro de ella.";
  txt[PS_LUREPLANE] = "Avión señuelo";
  txt[PS_LUREPLANEINFO] = "Pilota una Cessna que remolca un señuelo con forma de pájaro: el halcón va a por el señuelo.";
  txt[PS_SELECTFALCON] = "Elige tu halcón";
  txt[PS_PEREGRINE] = "Halcón peregrino";
  txt[PS_PEREGRINEINFO] = "Más rápido y con más facilidad para elevarse.";
  txt[PS_GYRFALCON] = "Halcón gerifalte";
  txt[PS_GYRFALCONINFO] = "Más pesado y lento, pero cuando te alcanza casi nunca falla.";
  txt[PS_ROCROWPILOT] = "Piloto";
  txt[PS_ROCROWPOINTS] = "Puntos";
  txt[PS_ROCROWFALCON] = "Halcón";
  txt[PS_ROCROWDATE] = "Fecha";
  txt[PS_ROCROWNEWRECORDBANNER] = "¡NUEVO RÉCORD!";
  txt[PS_ROCROWHEIGHT] = "Altura";
  txt[PS_ROCROWWIND] = "Viento";
  txt[PS_ROCROWCAPTUREIN] = "Captura en";
  txt[PS_ROCROWSPEED] = "Velocidad";
  txt[PS_UNOFFICIALVERSION] = "Versión no oficial basada en PicaSim, de Danny Chapman";
  txt[PS_FORKABOUTNOTE] = "PicaSim Falconry es una versión modificada, gratuita y no oficial de PicaSim, sin relación con su autor ni respaldada por él. Lo que sigue es la descripción original de PicaSim escrita por su autor.";
  txt[PS_FORKCREDITSTEXT] = "PicaSim Falconry es obra de TheBillyBits, a partir de PicaSim, de Danny Chapman. Es una versión modificada y no oficial, sin relación con él ni respaldada por él.\n\nNovedades de esta versión: las modalidades de cetrería (FalconryRC y Avión señuelo), el halcón peregrino y el gerifalte, la introducción con el piloto y el cetrero, el escenario del campo de cetrería y la traducción al español.\n\nLa imagen de portada, los retratos de los halcones y la miniatura del cuervo se generaron con Google Gemini. Las voces de FalconryRC se sintetizaron con Windows SAPI (voz Microsoft Helena). Los demás modelos y texturas de esta versión se generaron con los scripts de su carpeta tools.\n\nProblemas y sugerencias sobre esta versión: cetreria_mant_2026@outlook.com o https://github.com/TheBillyBits/PicaSim_Falconry/issues. Por favor, no contactes con el autor original por esta versión.\n\n\nCréditos originales de PicaSim:\n\n";
  txt[PS_FORKLICENCETEXT] = "PicaSim Falconry es una versión modificada y no oficial de PicaSim, hecha por TheBillyBits. Sus cambios se publican bajo la misma licencia, PolyForm Noncommercial 1.0.0: solo se permite el uso no comercial. La licencia (LICENSE.txt) y los avisos de terceros (THIRD_PARTY_NOTICES.md) están en la carpeta de instalación.\n\n";
}
