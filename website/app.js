/* A lightweight, dependency-free guide. All user-visible copy lives here. */
const URLS = Object.freeze({
 repo:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE',
 releases:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases',
 onlyReleases:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/tag/Zelyonaya_2',
 themeReleases:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/tag/Zelyonaya_1',
 aura:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki/AURA-Rethinking-Extrusion-on-the-Ender-3-V3-SE',
 actions:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki/Compiling-the-Firmware-using-Github-Actions',
 flashing:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki/Flashing-your-Printer',
 wiki:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/wiki',
 script:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/blob/c13_sd/SlicerScripts/orca_parser.py',
 lcd:'https://github.com/navaismo/Octoprint-LCD_E3V3SE/releases/tag/v0.1.1',
 m73:'https://github.com/navaismo/Octoprint-LCD_E3V3SE/wiki/Enable-M73-Support',
 shaping:'https://github.com/navaismo/Octoprint-Pinput_Shaping',
 shapingReleases:'https://github.com/navaismo/Octoprint-Pinput_Shaping/releases',
 eduard:'https://github.com/eduard-sukharev/TJC-firmware-reverse-engineering',
 cacomixtle:'https://github.com/navaismo/cacomixtlePad',
 issues:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/issues',
 branches:'https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/tree/'
});

const translations = {
es: {
 heroTag:'GUÍA AMIGABLE PARA TU ENDER-3 V3 SE',heroTitle:'Tu impresora.<br><em>Una mejor experiencia.</em>',heroDesc:'Instala Marlin, prepara tu impresora y descubre sus funciones. Sin perderte entre comandos ni archivos complicados.',heroOne:'Paso a paso',heroTwo:'Para principiantes',heroThree:'3 formas de imprimir',heroButton:'Elegir mi versión',heroReady:'Listo para empezar',chooserKicker:'PRIMERO, LO IMPORTANTE',chooserTitle:'¿Cómo quieres imprimir?',chooserDesc:'Elige la forma en que usarás tu impresora. La guía se adapta a tu elección.',onlyTab:'Solo Host',onlySub:'OctoPrint · sin impresiones SD',sdTab:'Solo SD',sdSub:'Imprime desde la tarjeta',hostTab:'Host + SD',hostSub:'OctoPrint y tarjeta SD',tocHeading:'EN ESTA GUÍA',tocHelp:'¿Necesitas ayuda?',tocKlipperTitle:'¿Deseas probar Klipper con soporte LCD y Auto Z Offset?',footerText:'Hecho por la comunidad, para la comunidad. Proyecto liderado por Kraplax (RU) y Navaismo (MX).',
 sectionIntro:'TU VERSIÓN',guideLabel:'GUÍA RÁPIDA',statusDev:'EN DESARROLLO',statusStable:'RAMA DISPONIBLE',introOnly:'Marlin 2.1.x · Solo Host',introSd:'Marlin 2.1.x · Solo SD',introHost:'Marlin 2.1.x · Host Support',introOnlyDesc:'Una experiencia centrada en OctoPrint. La impresora se controla desde el host y la pantalla recibe sus detalles y miniaturas. No imprime archivos desde la SD.',introSdDesc:'La opción más sencilla si quieres imprimir directamente desde la tarjeta SD de la impresora, sin tener un host conectado.',introHostDesc:'Conecta OctoPrint para ver información y miniaturas en pantalla, sin perder la opción de imprimir archivos desde la SD.',introOnlyNote:'Firmware C13 probado en una impresora real. Instala una compilación compatible y el plugin LCD E3V3SE 0.1.1, unificado para las variantes Solo Host y Host + SD.',introSdNote:'Las variantes C13 se han probado en impresoras reales; las C14 están compiladas, pero esperan validación en hardware. Selecciona exactamente tu placa.',introHostNote:'La integración C13 se ha probado en hardware. La compatibilidad C14 requiere validación en impresora. Usa el plugin LCD E3V3SE 0.1.1, unificado para las variantes Solo Host y Host + SD.',branchLabel:'RAMAS',selectionOnly:'Editor’s Choice: Solo Host (C13 / C14). Menor uso de memoria y más trabajo delegado a OctoPrint. La SD sigue sirviendo para actualizar el firmware.',selectionSd:'Has elegido imprimir desde la SD. Selecciona C13 o C14 según la placa de tu impresora.',selectionHost:'Has elegido OctoPrint con soporte SD. Elige la placa correcta antes de descargar.',
 installTitle:'Instala el firmware',installLead:'Cinco pasos sencillos para dar el salto a Marlin. No necesitas programar nada.',installSteps:[['Revisa la placa de tu impresora','Comprueba si tu placa es C13 o C14 antes de descargar. No intercambies archivos entre modelos. Si no estás seguro, consulta la documentación de tu impresora.','🔎'],['Consigue el archivo correcto (.BIN)','Busca el firmware que indique explícitamente tu placa y tu variante. Revisa la fecha y la descripción de la versión: algunas publicaciones antiguas no corresponden a estas ramas.','📦'],['Prepara la tarjeta','Usa una SD/microSD con adaptador que funcione correctamente, formateada en FAT32. Coloca un solo archivo .BIN en la raíz. Cambia el nombre del archivo si el cargador ya había visto ese nombre.','💾'],['Actualiza desde la impresora','Con la impresora apagada, inserta la tarjeta en el lector de la impresora, no en la pantalla. Enciéndela y deja que termine el proceso sin quitar la tarjeta ni cortar la corriente.','🖨️'],['Confirma y vuelve a calibrar','Comprueba que la impresora inicia y responde. Después revisa los ajustes guardados y vuelve a nivelar antes de la primera impresión. Si cambian los valores predeterminados, restablécelos con el procedimiento del firmware.','✅']],releasesButton:'Ver versiones publicadas',buildButton:'Crear mi .BIN con GitHub Actions',wikiButton:'Wiki: configuración a medida',installFoot:'Importante: el archivo de firmware se instala con la SD incluso en “Solo Host”. Deshabilitar la impresión desde SD no deshabilita el cargador de actualizaciones.',releaseCaution:'No todos los .BIN de Releases corresponden a las ramas nuevas. Comprueba nombre, placa y compatibilidad antes de instalar; si aún no existe una versión publicada de tu rama, utiliza el flujo de compilación correspondiente.',
 basicsTitle:'Primeros pasos',basicsLead:'Después de instalarlo, dedica unos minutos a dejar la impresora bien ajustada. Haz una impresión pequeña de prueba antes de un proyecto grande.',basics:[['📏','Auto Z Offset','Inicia el ajuste automático de altura de la boquilla desde el menú de preparación o nivelación, si está habilitado. Comprueba siempre el resultado con una primera capa de prueba.','No asumas que el valor automático es perfecto: una boquilla demasiado baja puede rayar la cama.'],['▦','Bed Leveling','Limpia la cama y ejecuta el nivelado automático. Si tu versión ofrece un mapa de la cama, úsalo para identificar diferencias de altura.','Guarda los cambios desde Control → Store Settings, cuando corresponda.'],['↗','E-Steps de extrusión','Calienta la boquilla a la temperatura adecuada para tu material, marca el filamento y comprueba cuánto extruye al pedir 100 mm. Ajusta solo si la medida no coincide.','No uses un valor copiado de otra impresora: mide primero y vuelve a comprobar.'],['⚡','Velocidad y aceleración','Empieza con valores conservadores y una impresión pequeña. Incrementa poco a poco mientras observas vibraciones, calidad y adherencia.','Los valores máximos disponibles no son una velocidad recomendada para todas las piezas.']],basicsFoot:'Conserva una copia de tus valores anteriores: Z offset, E-steps, aceleraciones y ajustes de tu slicer. Tras cambiar de firmware, pueden requerir recalibración.',
 extrasTitle:'Conoce los menús extendidos',extrasLead:'Algunas funciones aparecen solo cuando las seleccionaste al crear tu firmware. Si no ves un menú, no significa que hayas instalado algo mal.',extras:[['Ajustes de pantalla','Controla brillo, atenuación y sonidos desde Prepare → Display Settings cuando la función correspondiente esté incluida.'],['Mapa visual de la cama','Con Bed Level Visualizer se añade Leveling → Bed Level Map. Verás una representación a color del nivelado; es una vista informativa y no mueve la impresora.'],['Ajustes de movimiento y otras opciones','Dependiendo de lo que habilitaste podrás encontrar extrusión personalizada, altura Z tras Home, preajustes de calentamiento, corrección de skew y otras herramientas.'],['¿Y el menú Input Shaping?','Ojo: el menú clásico de la pantalla funciona con Input Shaping heredado (M593). Si activaste FT_Motion, la configuración se hace con M493, no desde ese menú.']],extrasFoot:'La lista exacta de funciones depende del .BIN. Consulta la tabla de características de la rama que elegiste.',
 thumbnailsTitle:'Miniaturas desde tu slicer',thumbnailsLead:'Una pequeña vista previa del modelo ayuda a reconocer la impresión. La forma de enviarla es distinta si imprimes desde SD o desde OctoPrint.',thumbSdTitle:'Para impresiones SD con OrcaSlicer',thumbSdDesc:'Activa una miniatura 96 × 96 en el slicer y usa el script orca_parser.py del repositorio como posprocesado de G-code. Este script prepara la miniatura para el firmware y añade información de capas. La forma exacta de configurar el posprocesado depende de tu instalación de OrcaSlicer.',thumbHostTitle:'Para impresiones enviadas por OctoPrint',thumbHostDesc:'El plugin LCD E3V3SE envía la miniatura y la información de progreso al firmware. Utiliza un G-code con miniatura compatible y progreso M73. En la variante Solo Host, la tarjeta SD no participa en la vista previa.',thumbAction:'Ver script de OrcaSlicer',thumbM73:'Cómo activar M73',thumbPicture:'Ejemplo de la pantalla del proyecto LCD E3V3SE',thumbFoot:'No mezcles los formatos: el flujo de miniaturas de SD y el renderizado mediante plugin usan mecanismos diferentes. Revisa la guía de tu variante.',
 pluginsTitle:'Añade OctoPrint a la experiencia',pluginsLead:'Una vez que el firmware y OctoPrint estén conectados, el plugin LCD E3V3SE puede mostrar miniaturas, avance de impresión, tiempo y mensajes en la pantalla de la Ender.',pluginsSteps:[['Instala el plugin LCD E3V3SE','Desde OctoPrint ve a Settings → Plugin Manager → Get More → Install from file. Instala la versión 0.1.1 del plugin y reinicia si se solicita.'],['Activa la vista previa','Abre Settings → LCD E3V3SE y revisa la opción Enable G-code Preview, el método de progreso M73 y las preferencias de pausa.'],['Haz una prueba corta','Conecta la impresora, realiza Home y lanza una pieza pequeña. Confirma que la miniatura aparece y que las acciones de pausa y reanudación funcionan.']],pluginLink:'Plugin LCD E3V3SE · versión 0.1.1',
 shapingTitle:'Opcional: Input Shaping con Pinput',shapingLead:'¿Quieres reducir vibraciones? Pinput Shaping te ayuda a medirlas con un sensor y encontrar ajustes más adecuados. No es necesario para comenzar a imprimir.',shapingSteps:[['Conecta un acelerómetro compatible','El plugin admite familias ADXL345 y LIS2DW según el adaptador o firmware del sensor. Colócalo firmemente en el cabezal para X y en la cama para Y, siguiendo su documentación.'],['Instala y configura Pinput Shaping','Añade el plugin en OctoPrint, selecciona correctamente el sensor y sus opciones de conexión, y realiza la comprobación de lecturas.'],['Ejecuta y revisa el resultado','Haz la prueba de resonancia, compara gráficas y verifica los ajustes propuestos con una impresión real. Algunos firmwares usan M495 nativo; otros necesitan el modo de prueba por software.']],shapingFoot:'Si utilizas un sensor USB, verifica que OctoPrint está conectado al puerto de la impresora y no al del sensor. FT_Motion (M493) y el menú clásico (M593) no se configuran igual.',shapingLink:'Ver Pinput Shaping',
 skinsTitle:'Una nueva personalidad para tu pantalla',skinsLead:'La edición Solo Host abre la puerta a cambiar el aspecto visual de la pantalla mediante un proyecto de personalización TJC. Esto es un paso adicional, separado de instalar el .BIN principal.',skinOctoTitle:'OctoPrint',skinOctoDesc:'Tema OctoPrint con detalles cian e información de impresión.',skinEvaTitle:'EVA-01',skinEvaDesc:'Tema inspirado en EVA-01 con colores morado, verde y negro.',skinConcept:'CAPTURAS REALES',skinDownload:'Descargar temas para la pantalla',skinOpen:'Ampliar collage',skinPhotoAlt:'Collage de fotografías reales del tema LCD:',skinFullSize:'Abrir imagen completa ↗',skinClose:'Cerrar',skinFoot:'Estas fotografías muestran los temas reales de la pantalla; no son archivos de firmware para instalar.',skinTjc:'La personalización de la pantalla TJC es un proceso separado. No uses un .BIN de la placa principal para actualizar la pantalla. Consulta el trabajo de Eduard sobre el firmware TJC.',skinEduardLink:'Trabajo de Eduard con TJC para personalizar la pantalla LCD',
 onlyMemoryTitle:'Más memoria libre, menos carga en Marlin',onlyMemoryDesc:'El firmware Solo Host prescinde de la impresión por SD y traslada el procesamiento de miniaturas a OctoPrint. Así reduce considerablemente el uso de memoria frente a las otras ramas, sin perder los controles de impresión y los menús de la pantalla.',padEyebrow:'DESCUBRE EL PROYECTO COMPLEMENTARIO',padHighlight:'Una nueva forma de controlar tu Ender',padDemoLabel:'DEMOSTRACIÓN DE LA INTERFAZ',padDemoHint:'Aquí aparecerá el GIF real de CacomixtlePad.',padDemoAlt:'Demostración animada de la interfaz de CacomixtlePad',padFeatureOne:'Android + USB',padFeatureTwo:'Controles de impresión',padFeatureThree:'Proyecto independiente',
 padTitle:'¿Prefieres controlar tu impresora desde Android?',padDesc:'Conoce CacomixtlePad, el proyecto alternativo para controlar tu impresora desde un dispositivo Android compatible mediante USB. Revisa sus requisitos de conexión y velocidad serial antes de usarlo.',padButton:'Explorar CacomixtlePad',
 commonLabel:'COMÚN A TODAS LAS VERSIONES',hostLabel:'SOLO PARA OCTOPRINT',onlyLabel:'EXTRA SOLO HOST',linkArrow:'Abrir guía ↗',moreTitle:'Recursos y ayuda',
 flashingLink:'Wiki: cómo actualizar la impresora',
 shapingOnlyReady:'El firmware Zelyonaya ya está preparado para Input Shaping. Puedes configurar Pinput Shaping y realizar las pruebas de resonancia siguiendo los pasos de esta sección.',
 pluginsCompatibility:'El plugin LCD E3V3SE 0.1.1 está unificado para c13_octoprint, c14_octoprint, c13_pure_octoprint y c14_pure_octoprint. Usa este mismo release para las cuatro ramas.',
 linearAdvanceWarning:'Importante: Linear Advance debe permanecer deshabilitado con el factor K = 0 (M900 K0) para evitar los problemas de extrusión conocidos tanto con FT_Motion como con el movimiento legacy.'
},
en: {
 heroTag:'A FRIENDLY GUIDE FOR YOUR ENDER-3 V3 SE',heroTitle:'Your printer.<br><em>A better experience.</em>',heroDesc:'Install Marlin, set up your printer, and discover its features. No complicated commands or confusing files.',heroOne:'Step by step',heroTwo:'Beginner friendly',heroThree:'3 ways to print',heroButton:'Choose my version',heroReady:'Ready to get started',chooserKicker:'FIRST THINGS FIRST',chooserTitle:'How do you want to print?',chooserDesc:'Choose the way you will use your printer. The guide adapts to your choice.',onlyTab:'Host Only',onlySub:'OctoPrint · no SD printing',sdTab:'SD Only',sdSub:'Print from the card',hostTab:'Host + SD',hostSub:'OctoPrint and SD card',tocHeading:'IN THIS GUIDE',tocHelp:'Need some help?',tocKlipperTitle:'Want to try Klipper with LCD support and Auto Z Offset?',footerText:'Made by the community, for the community. Project led by Kraplax (RU) and Navaismo (MX).',
 sectionIntro:'YOUR VERSION',guideLabel:'QUICK GUIDE',statusDev:'IN DEVELOPMENT',statusStable:'BRANCH AVAILABLE',introOnly:'Marlin 2.1.x · Host Only',introSd:'Marlin 2.1.x · SD Only',introHost:'Marlin 2.1.x · Host Support',introOnlyDesc:'An OctoPrint-first experience. Control the printer from the host and show print information and thumbnails on its display. Printing files from SD is disabled.',introSdDesc:'The simplest option if you want to print directly from your printer’s SD card, without a connected host.',introHostDesc:'Connect OctoPrint to show job information and thumbnails on the display while keeping SD printing available.',introOnlyNote:'C13 firmware tested on a real printer. Use a compatible firmware build and LCD E3V3SE plugin 0.1.1, unified for Host Only and Host + SD variants.',introSdNote:'C13 variants have been validated on physical machines. C14 variants build, but still await hardware validation. Choose the correct board.',introHostNote:'C13 integration has been validated on hardware. C14 still needs printer validation. Use LCD E3V3SE plugin 0.1.1, unified for Host Only and Host + SD variants.',branchLabel:'BRANCHES',selectionOnly:'Editor’s Choice: Host Only (C13 / C14). Lower firmware memory use with more work handled by OctoPrint. The SD card still installs firmware updates.',selectionSd:'You selected SD printing. Pick C13 or C14 based on your printer board.',selectionHost:'You selected OctoPrint with SD support. Verify your board before downloading.',
 installTitle:'Install the firmware',installLead:'Five simple steps to move to Marlin. No programming required.',installSteps:[['Identify your printer board','Check whether your board is C13 or C14 before downloading. Never swap firmware files between boards. If unsure, refer to the printer’s documentation.','🔎'],['Get the correct .BIN file','Find a firmware build explicitly matching your board and selected variant. Review the date and release notes: some older releases are not builds of these newer branches.','📦'],['Prepare the card','Use a working SD/microSD card and adapter formatted as FAT32. Place just one .BIN file in the root folder. Change its filename if your bootloader has already seen that name.','💾'],['Update from the printer','Power off the printer, insert the card into the printer’s slot, not the screen’s slot, and turn it on. Let the process finish without removing the card or disconnecting power.','🖨️'],['Confirm and recalibrate','Check that the printer starts and responds normally. Review saved settings and re-level the bed before your first print. If defaults have changed, reset them following the firmware instructions.','✅']],releasesButton:'Browse published releases',buildButton:'Build my .BIN with GitHub Actions',wikiButton:'Wiki: custom configuration',installFoot:'Important: Host Only still uses an SD card to flash firmware. Disabling SD printing does not disable the firmware-update bootloader.',releaseCaution:'Not every .BIN under Releases belongs to these new branches. Verify its name, target board, and compatibility. If no matching release exists yet, use the build workflow for that branch.',
 basicsTitle:'First-time setup',basicsLead:'After installing, spend a few minutes setting everything up. Make a small test print before starting a long job.',basics:[['📏','Auto Z Offset','Run automatic nozzle-height calibration in the preparation or leveling menu if this feature is enabled. Always confirm the result with a first-layer test.','Automatic does not mean infallible: a nozzle that is too low can scratch the bed.'],['▦','Bed Leveling','Clean the build plate and run automatic bed leveling. If your firmware includes a bed map, use it to spot height differences.','Save changes with Control → Store Settings when appropriate.'],['↗','Extruder E-steps','Heat the nozzle for your material, mark the filament, and measure the actual extrusion when requesting 100 mm. Adjust only if it does not match.','Do not copy somebody else’s E-steps: measure and verify.'],['⚡','Speed and acceleration','Start conservatively with a small test print. Increase gradually while observing vibrations, quality, and bed adhesion.','Maximum settings are not recommended print speeds for all objects.']],basicsFoot:'Keep a record of your previous Z offset, E-steps, acceleration, and slicer settings. You may need to recalibrate after flashing.',
 extrasTitle:'Discover extra display menus',extrasLead:'Some features only appear if you enabled them when building your firmware. Missing a menu does not necessarily mean anything went wrong.',extras:[['Display settings','Adjust brightness, dimming, and sounds using Prepare → Display Settings when those options were included in your build.'],['Visual bed map','Bed Level Visualizer adds Leveling → Bed Level Map. It shows a colored view of your mesh; it is informational and does not move the printer.'],['Motion and additional tools','Depending on your build, you may find custom extrusion, Z height after homing, extra preheat presets, skew correction, and other features.'],['Where is the Input Shaping menu?','The LCD’s legacy Input Shaping menu uses M593. When FT_Motion is enabled, use M493 instead; the legacy LCD menu does not configure FT_Motion.']],extrasFoot:'Available features depend on the .BIN you install. See the features table for your specific branch.',
 thumbnailsTitle:'Thumbnails from your slicer',thumbnailsLead:'A miniature preview helps you recognize each print. The way it is transferred depends on whether you print from SD or OctoPrint.',thumbSdTitle:'For SD printing with OrcaSlicer',thumbSdDesc:'Enable a 96 × 96 thumbnail in your slicer and add the repository’s orca_parser.py script as G-code post-processing. It prepares the thumbnail for this firmware and adds layer information. Exact post-processing setup depends on your OrcaSlicer installation.',thumbHostTitle:'For OctoPrint jobs',thumbHostDesc:'The LCD E3V3SE plugin sends thumbnails and progress information to the printer. Use G-code with a compatible thumbnail and M73 progress. With Host Only, the SD card is not involved in preview rendering.',thumbAction:'View OrcaSlicer script',thumbM73:'How to enable M73',thumbPicture:'Example from the LCD E3V3SE project',thumbFoot:'Do not confuse the two methods: SD thumbnails and host-rendered thumbnails use different mechanisms. Follow your variant’s instructions.',
 pluginsTitle:'Bring OctoPrint into the picture',pluginsLead:'Once the printer is connected to OctoPrint, LCD E3V3SE can show thumbnails, progress, elapsed time, and status messages on the Ender’s display.',pluginsSteps:[['Install LCD E3V3SE','In OctoPrint, open Settings → Plugin Manager → Get More → Install from file. Install plugin version 0.1.1 and restart when requested.'],['Enable preview','Go to Settings → LCD E3V3SE and review Enable G-code Preview, M73 progress, and pause behavior.'],['Run a short test','Connect your printer, home the axes, and print a small item. Verify that the thumbnail appears and that pause and resume work properly.']],pluginLink:'LCD E3V3SE plugin · version 0.1.1',
 shapingTitle:'Optional: Input Shaping with Pinput',shapingLead:'Want to reduce vibrations? Pinput Shaping can measure them using an accelerometer and suggest better settings. You do not need it to start printing.',shapingSteps:[['Attach a compatible accelerometer','The plugin supports ADXL345 and LIS2DW families, depending on sensor hardware and firmware. Secure it to the toolhead for X and the bed for Y as described in the project.'],['Install and configure Pinput Shaping','Add the plugin in OctoPrint, choose your sensor and communication settings, and confirm that sensor readings are working.'],['Test and inspect the result','Run a resonance test, compare the graphs, and validate suggested settings with a real test print. Some builds use native M495; others need the software test mode.']],shapingFoot:'With USB sensors, make sure OctoPrint connects to the printer’s port, not the sensor’s port. FT_Motion (M493) and legacy shaping (M593) are configured differently.',shapingLink:'Explore Pinput Shaping',
 skinsTitle:'Give your display a new look',skinsLead:'Host Only can use a separate TJC display customization project to change the on-screen design. This is an additional process, not part of flashing the main .BIN.',skinOctoTitle:'OctoPrint',skinOctoDesc:'OctoPrint theme with cyan accents and print information.',skinEvaTitle:'EVA-01',skinEvaDesc:'EVA-01-inspired theme in purple, green, and black.',skinConcept:'REAL CAPTURES',skinDownload:'Download display themes',skinOpen:'Enlarge collage',skinPhotoAlt:'Collage of real LCD theme photos:',skinFullSize:'Open full-size image ↗',skinClose:'Close',skinFoot:'These photos show real display themes; they are not flashable firmware files.',skinTjc:'TJC display customization is a separate process. Never use a mainboard .BIN to flash the display. See Eduard’s work on TJC firmware.',skinEduardLink:'Eduard’s TJC work for reskinning the LCD',
 onlyMemoryTitle:'More free memory, less work for Marlin',onlyMemoryDesc:'Host Only drops SD printing support and moves thumbnail processing to OctoPrint. That significantly reduces firmware memory use compared with the other branches, while preserving on-screen menus and print controls.',padEyebrow:'MEET THE COMPANION PROJECT',padHighlight:'A fresh way to control your Ender',padDemoLabel:'INTERFACE DEMO',padDemoHint:'Your real CacomixtlePad GIF will appear here.',padDemoAlt:'Animated preview of the CacomixtlePad interface',padFeatureOne:'Android + USB',padFeatureTwo:'Print controls',padFeatureThree:'Independent project',
 padTitle:'Prefer to control your printer with Android?',padDesc:'Meet CacomixtlePad, an alternative project for controlling your printer from a compatible Android device over USB. Check its serial-speed and connection requirements first.',padButton:'Explore CacomixtlePad',
 commonLabel:'FOR EVERY VERSION',hostLabel:'OCTOPRINT ONLY',onlyLabel:'HOST ONLY EXTRA',linkArrow:'Open guide ↗',moreTitle:'Resources and support',
 flashingLink:'Wiki: how to flash your printer',
 shapingOnlyReady:'The Zelyonaya firmware is already ready for Input Shaping. Configure Pinput Shaping and run resonance tests by following the steps in this section.',
 pluginsCompatibility:'LCD E3V3SE plugin 0.1.1 is unified for c13_octoprint, c14_octoprint, c13_pure_octoprint, and c14_pure_octoprint. Use this same release for all four branches.',
 linearAdvanceWarning:'Important: Linear Advance must remain disabled with the K-factor set to 0 (M900 K0) to avoid known extrusion problems with both FT_Motion and legacy motion.'
},
ru: {
 heroTag:'ПОНЯТНОЕ РУКОВОДСТВО ДЛЯ ENDER-3 V3 SE',heroTitle:'Ваш принтер.<br><em>Больше возможностей.</em>',heroDesc:'Установите Marlin, настройте принтер и изучите новые функции. Без сложных команд и запутанных инструкций.',heroOne:'Пошагово',heroTwo:'Для начинающих',heroThree:'3 способа печати',heroButton:'Выбрать версию',heroReady:'Можно начинать',chooserKicker:'СНАЧАЛА ГЛАВНОЕ',chooserTitle:'Как вы хотите печатать?',chooserDesc:'Выберите способ печати. Руководство подстроится под ваш выбор.',onlyTab:'Только хост',onlySub:'OctoPrint · без печати с SD',sdTab:'Только SD',sdSub:'Печать с карты памяти',hostTab:'Хост + SD',hostSub:'OctoPrint и карта памяти',tocHeading:'В ЭТОМ РУКОВОДСТВЕ',tocHelp:'Нужна помощь?',tocKlipperTitle:'Хотите попробовать Klipper с поддержкой LCD и Auto Z Offset?',footerText:'Сделано сообществом для сообщества. Руководители проекта: Kraplax (RU) и Navaismo (MX).',
 sectionIntro:'ВАША ВЕРСИЯ',guideLabel:'КРАТКОЕ РУКОВОДСТВО',statusDev:'В РАЗРАБОТКЕ',statusStable:'ВЕТКА ДОСТУПНА',introOnly:'Marlin 2.1.x · Только хост',introSd:'Marlin 2.1.x · Только SD',introHost:'Marlin 2.1.x · Поддержка хоста',introOnlyDesc:'Вариант для работы через OctoPrint. Принтер управляется с хоста, а экран показывает информацию и миниатюры. Печать файлов с SD отключена.',introSdDesc:'Самый простой вариант для печати непосредственно с карты памяти без подключённого компьютера или сервера.',introHostDesc:'Используйте OctoPrint для отображения информации и миниатюр, сохранив возможность печати с карты SD.',introOnlyNote:'Прошивка C13 проверена на реальном принтере. Используйте совместимую сборку и плагин LCD E3V3SE 0.1.1, единый для вариантов «Только хост» и «Хост + SD».',introSdNote:'Варианты C13 проверены на реальном оборудовании. C14 компилируется, но пока ожидает проверки на принтере. Выберите правильную плату.',introHostNote:'Интеграция C13 проверена на оборудовании. Для C14 нужна проверка на принтере. Используйте плагин LCD E3V3SE 0.1.1, единый для вариантов «Только хост» и «Хост + SD».',branchLabel:'ВЕТКИ',selectionOnly:'Editor’s Choice: только хост (C13 / C14). Прошивка использует меньше памяти, а OctoPrint выполняет больше работы. SD-карта по-прежнему нужна для обновлений.',selectionSd:'Выбрана печать с SD. Укажите C13 или C14 в соответствии с вашей платой.',selectionHost:'Выбран OctoPrint с поддержкой SD. Перед загрузкой проверьте плату.',
 installTitle:'Установка прошивки',installLead:'Пять простых шагов для установки Marlin. Программировать ничего не нужно.',installSteps:[['Узнайте модель платы','Перед загрузкой проверьте, установлена ли у вас плата C13 или C14. Не используйте прошивку от другой платы. При сомнениях обратитесь к документации принтера.','🔎'],['Скачайте нужный .BIN','Выберите прошивку именно для вашей платы и варианта. Проверьте дату и описание релиза: некоторые старые версии не соответствуют новым веткам.','📦'],['Подготовьте карту памяти','Возьмите исправную карту SD/microSD с адаптером и отформатируйте её в FAT32. Поместите один файл .BIN в корень. Если загрузчик уже видел это имя, переименуйте файл.','💾'],['Обновите принтер','Выключите принтер, вставьте карту в разъём на принтере, а не на экране, и включите питание. Не извлекайте карту и не отключайте питание до завершения.','🖨️'],['Проверьте и настройте','Убедитесь, что принтер включается и отвечает. Проверьте сохранённые параметры и заново выполните выравнивание стола перед печатью. При необходимости сбросьте значения согласно инструкции.','✅']],releasesButton:'Посмотреть релизы',buildButton:'Собрать .BIN через GitHub Actions',wikiButton:'Wiki: настройка прошивки',installFoot:'Важно: даже в варианте «Только хост» обновление прошивки выполняется с SD. Отключение печати с карты не отключает загрузчик обновлений.',releaseCaution:'Не все .BIN из Releases относятся к новым веткам. Проверьте название, модель платы и совместимость. Если нужного релиза ещё нет, воспользуйтесь сборкой для соответствующей ветки.',
 basicsTitle:'Первые настройки',basicsLead:'После установки потратьте несколько минут на калибровку. Перед долгой работой сделайте небольшую пробную печать.',basics:[['📏','Автоматический Z Offset','Запустите автоматическую настройку высоты сопла через меню подготовки или выравнивания, если функция включена. Проверьте результат тестом первого слоя.','Автоматический расчёт может ошибиться: слишком низкое сопло повредит стол.'],['▦','Выравнивание стола','Очистите поверхность и выполните автоматическое выравнивание. Если доступна карта неровностей, посмотрите распределение высот.','При необходимости сохраните настройки через Control → Store Settings.'],['↗','E-steps экструдера','Нагрейте сопло до температуры материала, отметьте филамент и измерьте фактическую подачу при запросе 100 мм. Меняйте настройку только при расхождении.','Не копируйте чужие значения E-steps: измерьте подачу сами.'],['⚡','Скорость и ускорение','Начните с умеренных настроек и небольшой детали. Повышайте значения постепенно, следя за вибрацией, качеством и адгезией.','Максимальное доступное значение не означает безопасную скорость для любой модели.']],basicsFoot:'Запишите прежние значения Z offset, E-steps, ускорений и настроек слайсера. После смены прошивки может потребоваться калибровка.',
 extrasTitle:'Дополнительные меню',extrasLead:'Некоторые функции появляются только тогда, когда вы включили их при сборке прошивки. Отсутствие пункта меню не обязательно означает ошибку.',extras:[['Настройки экрана','Если опции включены, яркость, затемнение и звуки меняются в Prepare → Display Settings.'],['Карта поверхности стола','Bed Level Visualizer добавляет Leveling → Bed Level Map. Цветная карта показывает измерения и не перемещает принтер.'],['Движение и другие инструменты','В зависимости от сборки доступны настройка экструзии, высота Z после Home, дополнительные профили нагрева, коррекция перекоса и другие функции.'],['Где находится Input Shaping?','Обычное меню экрана использует старый механизм M593. Если включён FT_Motion, настройка выполняется командой M493, а не в этом меню.']],extrasFoot:'Точный набор функций зависит от .BIN. Смотрите таблицу возможностей нужной ветки.',
 thumbnailsTitle:'Миниатюры из слайсера',thumbnailsLead:'Предпросмотр помогает узнать модель до начала печати. Способ передачи различается для SD и OctoPrint.',thumbSdTitle:'Для SD и OrcaSlicer',thumbSdDesc:'Включите миниатюру 96 × 96 в слайсере и добавьте скрипт orca_parser.py из репозитория в постобработку G-code. Он подготавливает изображение для прошивки и добавляет информацию о слоях. Способ настройки постобработки зависит от вашей версии OrcaSlicer.',thumbHostTitle:'Для печати через OctoPrint',thumbHostDesc:'Плагин LCD E3V3SE передаёт миниатюру и информацию о прогрессе в прошивку. Используйте G-code с совместимым изображением и командами прогресса M73. В варианте «Только хост» карта SD не участвует.',thumbAction:'Скрипт для OrcaSlicer',thumbM73:'Как включить M73',thumbPicture:'Пример из проекта LCD E3V3SE',thumbFoot:'Не смешивайте механизмы: миниатюры SD и передача через хост устроены по-разному. Следуйте инструкции своего варианта.',
 pluginsTitle:'Подключите OctoPrint',pluginsLead:'После подключения к OctoPrint плагин LCD E3V3SE может показывать миниатюры, прогресс, время и сообщения на экране Ender.',pluginsSteps:[['Установите LCD E3V3SE','В OctoPrint откройте Settings → Plugin Manager → Get More → Install from file. Установите версию плагина 0.1.1 и перезапустите OctoPrint при необходимости.'],['Включите предпросмотр','В Settings → LCD E3V3SE проверьте Enable G-code Preview, прогресс M73 и настройки паузы.'],['Сделайте короткий тест','Подключите принтер, выполните Home и напечатайте небольшую модель. Проверьте отображение миниатюры, паузу и продолжение.']],pluginLink:'Плагин LCD E3V3SE · версия 0.1.1',
 shapingTitle:'Дополнительно: Pinput Shaping',shapingLead:'Хотите уменьшить вибрации? Pinput Shaping измеряет их акселерометром и помогает подобрать настройки. Для начала печати это необязательно.',shapingSteps:[['Закрепите совместимый акселерометр','Поддерживаются семейства ADXL345 и LIS2DW при наличии подходящего адаптера и прошивки датчика. Для X закрепите его на головке, для Y на столе, согласно документации проекта.'],['Установите и настройте плагин','Добавьте Pinput Shaping в OctoPrint, выберите датчик и порт, затем проверьте его показания.'],['Измерьте и проверьте результаты','Проведите тест резонанса, сравните графики и проверьте предложенные настройки на тестовой печати. Одни прошивки используют M495, другие режим программного теста.']],shapingFoot:'При USB-датчике убедитесь, что OctoPrint подключён к порту принтера, а не датчика. FT_Motion (M493) и старый режим (M593) настраиваются по-разному.',shapingLink:'Открыть Pinput Shaping',
 skinsTitle:'Новый стиль вашего экрана',skinsLead:'Вариант «Только хост» позволяет менять оформление экрана через отдельный проект настройки TJC. Это дополнительный этап, не связанный с установкой основного .BIN.',skinOctoTitle:'OctoPrint',skinOctoDesc:'Тема OctoPrint с голубыми акцентами и информацией о печати.',skinEvaTitle:'EVA-01',skinEvaDesc:'Тема в фиолетовом, зелёном и чёрном цветах, вдохновлённая EVA-01.',skinConcept:'РЕАЛЬНЫЕ СНИМКИ',skinDownload:'Скачать темы экрана',skinOpen:'Увеличить коллаж',skinPhotoAlt:'Коллаж реальных фотографий темы экрана:',skinFullSize:'Открыть изображение в полном размере ↗',skinClose:'Закрыть',skinFoot:'На фотографиях показаны реальные темы экрана; это не файлы прошивки.',skinTjc:'Настройка экрана TJC выполняется отдельно. Не используйте .BIN основной платы для прошивки дисплея. Ознакомьтесь с работой Эдуарда по прошивке TJC.',skinEduardLink:'Работа Эдуарда с TJC для оформления LCD-экрана',
 onlyMemoryTitle:'Меньше расход памяти, больше возможностей',onlyMemoryDesc:'В варианте Host Only отключена печать с SD, а обработка миниатюр передана OctoPrint. Это заметно уменьшает использование памяти прошивки по сравнению с другими ветками, сохраняя меню и управление печатью на экране.',padEyebrow:'ЗНАКОМЬТЕСЬ С ДРУГИМ ПРОЕКТОМ',padHighlight:'Новый способ управлять вашим Ender',padDemoLabel:'ДЕМОНСТРАЦИЯ ИНТЕРФЕЙСА',padDemoHint:'Здесь появится GIF интерфейса CacomixtlePad.',padDemoAlt:'Анимированная демонстрация интерфейса CacomixtlePad',padFeatureOne:'Android + USB',padFeatureTwo:'Управление печатью',padFeatureThree:'Отдельный проект',
 padTitle:'Хотите управлять принтером с Android?',padDesc:'Обратите внимание на CacomixtlePad: альтернативный проект для управления принтером с совместимого устройства Android через USB. Сначала проверьте требования к скорости и подключению.',padButton:'Открыть CacomixtlePad',
 commonLabel:'ДЛЯ ВСЕХ ВАРИАНТОВ',hostLabel:'ТОЛЬКО OCTOPRINT',onlyLabel:'ТОЛЬКО ХОСТ',linkArrow:'Открыть ↗',moreTitle:'Помощь и ресурсы',
 flashingLink:'Wiki: как прошить принтер',
 shapingOnlyReady:'Прошивка Zelyonaya уже готова к работе с Input Shaping. Настройте Pinput Shaping и выполните тесты резонанса по инструкции в этом разделе.',
 pluginsCompatibility:'Плагин LCD E3V3SE 0.1.1 унифицирован для c13_octoprint, c14_octoprint, c13_pure_octoprint и c14_pure_octoprint. Используйте один и тот же релиз для всех четырёх веток.',
 linearAdvanceWarning:'Важно: Linear Advance должен оставаться отключённым с коэффициентом K = 0 (M900 K0), чтобы избежать известных проблем экструзии как с FT_Motion, так и с обычным режимом движения (legacy).'
}
};


// Phase 4C.2: published facts and existing-guide clarifications; no future release is enabled here.
Object.assign(translations.en, {
 "skipGuide": "Skip to guide",
 "languageResources": "Language and resources",
 "selectLanguage": "Select language",
 "firmwareVariants": "Firmware variants",
 "onThisPage": "On this page",
 "variantCaption": "Choose the board and firmware source",
 "sourceColumn": "Firmware source",
 "boardColumn": "Board / build environment",
 "featuresColumn": "Printing / LCD / preview",
 "boardCheck": "Read the PCB revision (C13 or C14) and actual MCU marking before choosing a BIN. The printer model alone does not identify the board. C13 uses the configured STM32F103RE-class target, including the GD303 configuration; C14 uses STM32F401RE. If unsure, stop and consult the board-specific flashing guide.",
 "sourceAvailability": "Source branches are not binary downloads. A branch being available does not mean its current features are included in an older release. Match the board, variant and release notes.",
 "standardTheme": "Standard LCD",
 "evaTheme": "EVA01 cosmetic variant",
 "printOnly": "Host only; M9001 v2 preview",
 "printSd": "SD jobs; native preview",
 "printCombined": "SD: native preview; host: M9001 v1",
 "publishedTitle": "Currently published Only Host packages — checked 12 December 2026",
 "publishedLead": "Zelyonaya_1 contains these C13 mainboard binaries inside separate theme ZIPs:",
 "c14BinaryWarning": "Neither ZIP contains a C14 binary. Do not install a C13 BIN on C14. C14 Pure has a source branch; use only a verified build for that board. A theme name does not select the board.",
 "tftSeparation": "The printer BIN and the display TFT resources are different files and separate installation steps. Installing a theme is optional; use the resources matching your firmware variant.",
 "introOnlyNote": "C13 integration has physical test coverage. C14 protocol support is not completed C14 hardware validation. LCD E3V3SE 0.1.1 supports both Only Host and Host + SD; EVA01 belongs to the C13 Pure family.",
 "thumbHostV1": "For a streamed Host + SD job, LCD E3V3SE 0.1.1 uses M9001 v1 to send the preview. For a job read from the printer SD card, use the native SD path below.",
 "thumbHostV2": "Only Host and C13 EVA01 use M9001 v2: OctoPrint processes and sends the thumbnail. There is no printer-side SD job parser. The unified LCD E3V3SE 0.1.1 plugin detects the matching protocol.",
 "relatedHostPlugin": "Related: plugin for host variants",
 "buildChoiceNote": "Build from the source branch for your actual board and variant. Read that branch’s instructions and effective build options. Features consume memory; respect the build’s eligibility checks. A source link is not a promise that every option combination fits.",
 "nativePinputScope": "Source workflows offer native Pinput events on C13 combined, Pure and EVA01, and C14 Pure. C14 combined has no such workflow option. Native M495 alone is not enough: use Detect Firmware and Detect Native M495 in the plugin; the host-armed backend requires PIS v2 / READY:2. Keep all motion and sensor capability checks.",
 "shapingOnlyReady": "Zelyonaya_1 release notes include resonance support. For another BIN or a custom build, detect capabilities instead of inferring them from the family name or compiled FT Motion.",
 "pluginsCompatibility": "LCD E3V3SE 0.1.1 supports combined M9001 v1 and Pure/EVA01 M9001 v2. Protocol compatibility is separate from physical validation: its published printing tests cover C13; C14 hardware validation remains pending.",
 "captureScope": "Menu demonstrations are project reference captures, including C13 recordings. Appearance and optional menus can differ with the board and build; these are not fresh tests of every variant.",
 "calibrationFailure": "An unsuccessful measurement is not a valid calibration. Stop and follow the recovery procedure for your firmware before attempting a first layer.",
 "calibrationKeep": "Back up your Z offset, E-steps, mesh and slicer settings. A version-name change alone is not a reason to reset EEPROM or replace measured calibration. Follow the matching firmware’s migration instructions."
});
Object.assign(translations.es, {
 "skipGuide": "Ir a la guía",
 "languageResources": "Idioma y recursos",
 "selectLanguage": "Seleccionar idioma",
 "firmwareVariants": "Variantes de firmware",
 "onThisPage": "En esta página",
 "variantCaption": "Elige la placa y las fuentes del firmware",
 "sourceColumn": "Fuentes del firmware",
 "boardColumn": "Placa / entorno de compilación",
 "featuresColumn": "Impresión / LCD / miniatura",
 "boardCheck": "Lee la revisión de la PCB (C13 o C14) y el marcado real del MCU antes de elegir un BIN. El modelo de impresora no identifica la placa. C13 usa el target configurado de clase STM32F103RE, incluida la configuración GD303; C14 usa STM32F401RE. Si tienes dudas, detente y consulta la guía de instalación para tu placa.",
 "sourceAvailability": "Las ramas de código no son descargas de binarios. Que exista una rama no significa que sus funciones actuales estén incluidas en una versión anterior. Comprueba placa, variante y notas de la versión.",
 "standardTheme": "LCD estándar",
 "evaTheme": "Variante cosmética EVA01",
 "printOnly": "Solo Host; miniatura M9001 v2",
 "printSd": "Trabajos SD; miniatura nativa",
 "printCombined": "SD: miniatura nativa; host: M9001 v1",
 "publishedTitle": "Paquetes Solo Host publicados — revisados el 12 de diciembre de 2026",
 "publishedLead": "Zelyonaya_1 incluye estos binarios C13 para la placa principal dentro de ZIP de temas separados:",
 "c14BinaryWarning": "Ninguno de los ZIP contiene un binario C14. No instales un BIN C13 en C14. C14 Pure tiene una rama de código; usa únicamente una compilación verificada para esa placa. El nombre del tema no selecciona la placa.",
 "tftSeparation": "El BIN de la impresora y los recursos TFT de la pantalla son archivos y pasos de instalación distintos. Instalar un tema es opcional; usa los recursos correspondientes a tu variante de firmware.",
 "introOnlyNote": "La integración C13 cuenta con pruebas físicas. La compatibilidad del protocolo C14 no equivale a una validación física C14 terminada. LCD E3V3SE 0.1.1 admite Solo Host y Host + SD; EVA01 pertenece a la familia C13 Pure.",
 "thumbHostV1": "En un trabajo enviado por host a Host + SD, LCD E3V3SE 0.1.1 usa M9001 v1 para enviar la miniatura. Si el trabajo se lee desde la SD de la impresora, utiliza el flujo SD nativo que se explica abajo.",
 "thumbHostV2": "Solo Host y C13 EVA01 usan M9001 v2: OctoPrint procesa y envía la miniatura. No hay un parser de trabajos SD en la impresora. El plugin unificado LCD E3V3SE 0.1.1 detecta el protocolo correspondiente.",
 "relatedHostPlugin": "Relacionado: plugin para variantes host",
 "buildChoiceNote": "Compila desde la rama correspondiente a tu placa y variante. Revisa sus instrucciones y las opciones efectivas de compilación. Las funciones consumen memoria; respeta las comprobaciones de elegibilidad del build. Un enlace a las fuentes no garantiza que quepa cualquier combinación.",
 "nativePinputScope": "Los workflows ofrecen eventos Pinput nativos en C13 combinado, Pure y EVA01, y en C14 Pure. C14 combinado no tiene esa opción. M495 nativo por sí solo no basta: usa Detect Firmware y Detect Native M495 en el plugin; el backend armado por el host requiere PIS v2 / READY:2. Conserva todas las comprobaciones de movimiento y sensor.",
 "shapingOnlyReady": "Las notas de Zelyonaya_1 incluyen soporte de resonancia. Para otro BIN o un build personalizado, detecta sus capacidades en vez de deducirlas del nombre de la familia o de que FT Motion esté compilado.",
 "pluginsCompatibility": "LCD E3V3SE 0.1.1 admite M9001 v1 combinado y M9001 v2 de Pure/EVA01. La compatibilidad del protocolo es distinta de la validación física: sus pruebas de impresión publicadas cubren C13; la validación física C14 sigue pendiente.",
 "captureScope": "Las demostraciones son capturas de referencia del proyecto, incluidas grabaciones C13. El aspecto y los menús opcionales pueden variar según la placa y el build; no son pruebas nuevas de cada variante.",
 "calibrationFailure": "Una medición fallida no es una calibración válida. Detente y sigue el procedimiento de recuperación de tu firmware antes de intentar una primera capa.",
 "calibrationKeep": "Respalda tu Z offset, E-steps, malla y ajustes del slicer. Un cambio de nombre de versión no justifica por sí solo restablecer EEPROM ni sustituir calibraciones medidas. Sigue las instrucciones de migración del firmware correspondiente."
});
Object.assign(translations.ru, {
 "skipGuide": "Перейти к руководству",
 "languageResources": "Язык и ресурсы",
 "selectLanguage": "Выбрать язык",
 "firmwareVariants": "Варианты прошивки",
 "onThisPage": "На этой странице",
 "variantCaption": "Выберите плату и исходный код прошивки",
 "sourceColumn": "Исходный код",
 "boardColumn": "Плата / среда сборки",
 "featuresColumn": "Печать / LCD / миниатюра",
 "boardCheck": "Перед выбором BIN проверьте ревизию PCB (C13 или C14) и реальную маркировку MCU. Модель принтера не определяет плату. Для C13 используется настроенный target класса STM32F103RE, включая конфигурацию GD303; для C14 — STM32F401RE. При сомнениях остановитесь и обратитесь к инструкции по прошивке своей платы.",
 "sourceAvailability": "Ветки исходного кода не являются загрузками готовых BIN. Наличие ветки не означает, что её текущие функции есть в старом релизе. Сверьте плату, вариант и примечания к релизу.",
 "standardTheme": "Стандартный LCD",
 "evaTheme": "Оформление EVA01",
 "printOnly": "Только хост; миниатюра M9001 v2",
 "printSd": "Задания SD; собственный предпросмотр",
 "printCombined": "SD: собственный; хост: M9001 v1",
 "publishedTitle": "Опубликованные пакеты «Только хост» — проверено 12 декабря 2026 г.",
 "publishedLead": "Zelyonaya_1 содержит эти BIN для основной платы C13 в отдельных ZIP с темами:",
 "c14BinaryWarning": "Ни один ZIP не содержит BIN для C14. Не устанавливайте BIN C13 на C14. У C14 Pure есть ветка исходного кода; используйте только проверенную сборку для этой платы. Название темы не определяет плату.",
 "tftSeparation": "BIN принтера и ресурсы TFT экрана — разные файлы и отдельные этапы установки. Установка темы необязательна; ресурсы должны соответствовать варианту прошивки.",
 "introOnlyNote": "Интеграция C13 имеет физические проверки. Поддержка протокола C14 не означает завершённую проверку на плате C14. LCD E3V3SE 0.1.1 поддерживает «Только хост» и «Хост + SD»; EVA01 относится к семейству C13 Pure.",
 "thumbHostV1": "Для задания, передаваемого хостом в «Хост + SD», LCD E3V3SE 0.1.1 отправляет миниатюру через M9001 v1. Если принтер читает задание со своей SD, используйте описанный ниже собственный путь SD.",
 "thumbHostV2": "«Только хост» и C13 EVA01 используют M9001 v2: OctoPrint обрабатывает и отправляет миниатюру. Обработчика заданий SD в принтере нет. Единый плагин LCD E3V3SE 0.1.1 определяет подходящий протокол.",
 "relatedHostPlugin": "Связанный плагин для вариантов с хостом",
 "buildChoiceNote": "Собирайте из ветки для своей платы и варианта. Проверьте её инструкции и итоговые параметры сборки. Функции расходуют память; соблюдайте проверки допустимости сборки. Ссылка на исходники не гарантирует, что поместится любая комбинация.",
 "nativePinputScope": "События Pinput доступны в workflows C13 combined, Pure и EVA01, а также C14 Pure. У C14 combined такой опции нет. Одного M495 недостаточно: используйте Detect Firmware и Detect Native M495 в плагине; запуск с подтверждением хоста требует PIS v2 / READY:2. Соблюдайте все проверки движения и датчика.",
 "shapingOnlyReady": "Примечания Zelyonaya_1 включают поддержку резонансных тестов. Для другого BIN или своей сборки определяйте возможности, а не делайте вывод по названию семейства или наличию FT Motion в сборке.",
 "pluginsCompatibility": "LCD E3V3SE 0.1.1 поддерживает combined M9001 v1 и Pure/EVA01 M9001 v2. Совместимость протокола отличается от физической проверки: опубликованные тесты печати охватывают C13; проверка C14 остаётся незавершённой.",
 "captureScope": "Демонстрации — справочные материалы проекта, включая записи C13. Вид экрана и дополнительные меню зависят от платы и сборки; это не новые проверки каждого варианта.",
 "calibrationFailure": "Неудачное измерение не является действительной калибровкой. Остановитесь и выполните процедуру восстановления своей прошивки перед проверкой первого слоя.",
 "calibrationKeep": "Сохраните Z offset, E-steps, сетку и настройки слайсера. Одно изменение названия версии не требует сброса EEPROM или замены измеренной калибровки. Следуйте инструкции по миграции для своей прошивки."
});

// Static publication gates. No query parameter, browser preference or board selection can enable them.
// Deployment requires the matching source, release assets and Wiki to be public.
const releasePublication = Object.freeze({aura:true,profiles:false,pressureAdvance:true,autoOffsetRecovery:false});
const preparedReleaseCopy = {
 "en": {
  "aura": {
   "title": "AURA — optional",
   "body": "AURA combines Pressure Advance with centered triangular smoothing and dedicated extruder execution, using Marlin Fixed-Time Motion and Input Shaping. It is optional and OFF by default; explicit ON builds are available only for supported C13 standalone SD, Pure OctoPrint and EVA01. C14 and combined SD/host do not support AURA. Calibrate extrusion and PA for the selected build."
  },
  "profiles": {
   "title": "Build profiles and memory",
   "body": "Production, Diagnostic and Development keep explicit feature selections. AURA is opt-in. Only standalone C13 SD defaults custom extrusion, dimmer, Z-home and extra preheat menus OFF. Extended Leveling Debug remains manual-only. C13 product builds enforce the same 241,172 Flash / 26,214 static RAM budget in Actions and direct PlatformIO. SD Diagnostic with AURA and recorded C13 Combined defaults fail the budget; do not bypass it or assume a passing combined recipe."
  },
  "pressureAdvance": {
   "title": "Pressure Advance depends on firmware",
   "body": "Keep M900 K0 for affected historical released firmware. A separately validated AURA-enabled C13 build uses its own Pressure Advance controls and conservative K0 default; calibrate it using the matching documentation. This does not establish a universal TPU fix."
  },
  "autoOffsetRecovery": {
   "title": "Failed automatic measurement",
   "body": "For the matching published fail-safe implementation, a failed measurement preserves the prior offset and mesh. Use its explicit Home/Main recovery choice. Do not assume automatic retry, print resume or heater restart."
  }
 },
 "es": {
  "aura": {
   "title": "AURA — opcional",
   "body": "AURA combina Pressure Advance con suavizado triangular centrado y ejecución dedicada del extrusor, usando Fixed-Time Motion e Input Shaping de Marlin. Es opcional y está OFF por defecto; los builds ON solo están disponibles para C13 SD independiente, Pure OctoPrint y EVA01 compatibles. C14 y SD/host combinado no admiten AURA. Calibra la extrusión y PA para el build elegido."
  },
  "profiles": {
   "title": "Perfiles de compilación y memoria",
   "body": "Production, Diagnostic y Development conservan las selecciones explícitas de funciones. AURA es opt-in. Solo C13 SD standalone deja OFF por defecto extrusión personalizada, dimmer, Z-home y preheats extra. Leveling Debug extendido sigue siendo manual. Los builds de producto C13 aplican el mismo límite de 241,172 bytes Flash / 26,214 RAM estática en Actions y PlatformIO directo. SD Diagnostic con AURA y los defaults C13 Combined registrados exceden el límite; no lo omitas ni asumas una receta combinada válida."
  },
  "pressureAdvance": {
   "title": "Pressure Advance depende del firmware",
   "body": "Conserva M900 K0 en el firmware histórico publicado afectado. Un build C13 con AURA validado por separado usa sus propios controles de Pressure Advance y el default conservador K0; calíbralo con su documentación. Esto no demuestra una solución universal para TPU."
  },
  "autoOffsetRecovery": {
   "title": "Medición automática fallida",
   "body": "En la implementación fail-safe publicada correspondiente, una medición fallida conserva el offset y la malla anteriores. Usa su opción explícita Home/Main para recuperar. No asumas reintentos automáticos, reanudación de impresión ni reinicio de calentadores."
  }
 },
 "ru": {
  "aura": {
   "title": "AURA — дополнительная функция",
   "body": "AURA сочетает Pressure Advance с центрированным треугольным сглаживанием и отдельным исполнением экструдера, используя Marlin Fixed-Time Motion и Input Shaping. Функция необязательна и по умолчанию выключена; сборки ON доступны только для поддерживаемых C13 SD, Pure OctoPrint и EVA01. C14 и совмещённый режим SD/host не поддерживают AURA. Настройте экструзию и PA для выбранной сборки."
  },
  "profiles": {
   "title": "Профили сборки и память",
   "body": "Production, Diagnostic и Development сохраняют явно выбранные функции. AURA включается отдельно. Только C13 SD standalone по умолчанию выключает меню custom extrusion, dimmer, Z-home и extra preheat. Расширенная Leveling Debug остаётся ручной настройкой. Продуктовые сборки C13 используют одинаковый предел 241,172 байт Flash / 26,214 статической RAM в Actions и прямой PlatformIO. SD Diagnostic с AURA и зафиксированные defaults C13 Combined превышают предел; не обходите его и не считайте combined-конфигурацию автоматически допустимой."
  },
  "pressureAdvance": {
   "title": "Pressure Advance зависит от прошивки",
   "body": "Сохраняйте M900 K0 для затронутых исторических релизов. Отдельно проверенная сборка C13 с AURA использует собственные настройки Pressure Advance и консервативное значение K0; калибруйте её по соответствующей документации. Это не доказывает универсального решения проблем TPU."
  },
  "autoOffsetRecovery": {
   "title": "Неудачное автоматическое измерение",
   "body": "В соответствующей опубликованной fail-safe реализации неудачное измерение сохраняет прежние offset и сетку. Используйте явный выбор восстановления Home/Main. Не предполагайте автоматическую повторную попытку, продолжение печати или включение нагревателей."
  }
 }
};
const variants = [
 {branch:'c13_sd',mode:'sd',board:'C13',env:'STM32F103RET6_creality',theme:'standardTheme',printing:'printSd'},
 {branch:'c14_sd',mode:'sd',board:'C14',env:'STM32F401RE_creality',theme:'standardTheme',printing:'printSd'},
 {branch:'c13_octoprint',mode:'host',board:'C13',env:'STM32F103RET6_creality',theme:'standardTheme',printing:'printCombined'},
 {branch:'c14_octoprint',mode:'host',board:'C14',env:'STM32F401RE_creality',theme:'standardTheme',printing:'printCombined'},
 {branch:'c13_pure_octoprint',mode:'only',board:'C13',env:'STM32F103RET6_creality',theme:'standardTheme',printing:'printOnly'},
 {branch:'c13_octorpint_cleanu_eva01',mode:'only',board:'C13',env:'STM32F103RET6_creality',theme:'evaTheme',printing:'printOnly'},
 {branch:'c14_pure_octoprint',mode:'only',board:'C14',env:'STM32F401RE_creality',theme:'standardTheme',printing:'printOnly'}
];
function variantSelection(){
 return `<div class="variant-selection"><table class="variant-table"><caption>${esc(tr('variantCaption'))}</caption><thead><tr><th scope="col">${esc(tr('sourceColumn'))}</th><th scope="col">${esc(tr('boardColumn'))}</th><th scope="col">${esc(tr('featuresColumn'))}</th></tr></thead><tbody>${variants.filter(v=>v.mode===mode).map(v=>`<tr data-variant="${v.branch}"><th scope="row"><a href="${URLS.branches+v.branch}" target="_blank" rel="noopener noreferrer">${esc(v.branch)}</a></th><td><strong>${v.board}</strong><br><code>${v.env}</code></td><td>${esc(tr(v.printing))}<br>${esc(tr(v.theme))}</td></tr>`).join('')}</tbody></table></div>${note(tr('boardCheck'))}${note(tr('sourceAvailability'))}`;
}
const releaseDownloads = Object.freeze([
 {
  "case": "sd-production-off",
  "role": "sd",
  "board": "C13",
  "mode": "sd",
  "aura": false,
  "distribution": "Krasnaya7",
  "tag": "Krasnaya_7",
  "filename": "C13_Krasnaya7_SD_AURA_OFF.bin",
  "zip": "C13_Krasnaya7_SD_AURA_OFF.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Krasnaya_7/C13_Krasnaya7_SD_AURA_OFF.bin"
 },
 {
  "case": "sd-production-on",
  "role": "sd",
  "board": "C13",
  "mode": "sd",
  "aura": true,
  "distribution": "Krasnaya7",
  "tag": "Krasnaya_7",
  "filename": "C13_Krasnaya7_SD_AURA_ON.bin",
  "zip": "C13_Krasnaya7_SD_AURA_ON.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Krasnaya_7/C13_Krasnaya7_SD_AURA_ON.bin"
 },
 {
  "case": "pure-production-off",
  "role": "pure",
  "board": "C13",
  "mode": "only",
  "aura": false,
  "distribution": "Zelyonaya2",
  "tag": "Zelyonaya_2",
  "filename": "C13_Zelyonaya2_Pure_AURA_OFF.bin",
  "zip": "C13_Zelyonaya2_Pure_AURA_OFF.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Zelyonaya_2/C13_Zelyonaya2_Pure_AURA_OFF.bin"
 },
 {
  "case": "pure-production-on",
  "role": "pure",
  "board": "C13",
  "mode": "only",
  "aura": true,
  "distribution": "Zelyonaya2",
  "tag": "Zelyonaya_2",
  "filename": "C13_Zelyonaya2_Pure_AURA_ON.bin",
  "zip": "C13_Zelyonaya2_Pure_AURA_ON.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Zelyonaya_2/C13_Zelyonaya2_Pure_AURA_ON.bin"
 },
 {
  "case": "eva-production-off",
  "role": "eva",
  "board": "C13",
  "mode": "only",
  "aura": false,
  "distribution": "OctoEva01",
  "tag": "Zelyonaya_2",
  "filename": "C13_OctoEva01_Pure_AURA_OFF.bin",
  "zip": "C13_OctoEva01_Pure_AURA_OFF.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Zelyonaya_2/C13_OctoEva01_Pure_AURA_OFF.bin"
 },
 {
  "case": "eva-production-on",
  "role": "eva",
  "board": "C13",
  "mode": "only",
  "aura": true,
  "distribution": "OctoEva01",
  "tag": "Zelyonaya_2",
  "filename": "C13_OctoEva01_Pure_AURA_ON.bin",
  "zip": "C13_OctoEva01_Pure_AURA_ON.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Zelyonaya_2/C13_OctoEva01_Pure_AURA_ON.bin"
 },
 {
  "case": "c14_sd-production-off",
  "role": "c14_sd",
  "board": "C14",
  "mode": "sd",
  "aura": false,
  "distribution": "Krasnaya7",
  "tag": "Krasnaya_7_F401",
  "filename": "C14_Krasnaya7_SD_AURA_OFF.bin",
  "zip": "C14_Krasnaya7_SD_AURA_OFF.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Krasnaya_7_F401/C14_Krasnaya7_SD_AURA_OFF.bin"
 },
 {
  "case": "c14_host-production-off",
  "role": "c14_host",
  "board": "C14",
  "mode": "host",
  "aura": false,
  "distribution": "Belaya9",
  "tag": "Belaya_9_F401",
  "filename": "C14_Belaya9_Host_AURA_OFF.bin",
  "zip": "C14_Belaya9_Host_AURA_OFF.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Belaya_9_F401/C14_Belaya9_Host_AURA_OFF.bin"
 },
 {
  "case": "c14_pure-production-off",
  "role": "c14_pure",
  "board": "C14",
  "mode": "only",
  "aura": false,
  "distribution": "Zelyonaya2",
  "tag": "Zelyonaya_2_F401",
  "filename": "C14_Zelyonaya2_Pure_AURA_OFF.bin",
  "zip": "C14_Zelyonaya2_Pure_AURA_OFF.zip",
  "url": "https://github.com/navaismo/Marlin_bugfix_2.1_E3V3SE/releases/download/Zelyonaya_2_F401/C14_Zelyonaya2_Pure_AURA_OFF.bin"
 }
]);
const rolloutCopy = {
 "en": {
  "downloads": "Firmware by board and variant",
  "selection": "Choose the exact board, variant and AURA OFF/ON file. AURA remains OFF in source defaults. C14 binaries do not include AURA; their hardware validation remains pending. Check the release checksum before installing.",
  "held": "C13 Host + SD: source is available; no new BIN is offered because the approved default recipe exceeds the memory gate. No AURA recipe is qualified for this mode.",
  "article": "AURA engineering article",
  "historical": "Older C13 theme bundles",
  "legacy": "Zelyonaya_1 theme ZIPs contain older C13 mainboard BINs, not C14 firmware. Display resources are installed separately.",
  "aura": "AURA combines Pressure Advance with centered triangular smoothing and dedicated extruder execution, using Marlin Fixed-Time Motion and Input Shaping. It is optional and OFF by default; explicit ON builds are available only for supported C13 standalone SD, Pure OctoPrint and EVA01. C14 and combined SD/host do not support AURA. Calibrate extrusion and PA for the selected build."
 },
 "es": {
  "downloads": "Firmware por placa y variante",
  "selection": "Elige exactamente la placa, variante y archivo AURA OFF/ON. AURA sigue OFF en las fuentes. Los binarios C14 no incluyen AURA; su validación física sigue pendiente. Comprueba el checksum de la publicación antes de instalar.",
  "held": "C13 Host + SD: las fuentes están disponibles; no ofrecemos un BIN nuevo porque la receta predeterminada aprobada supera el límite de memoria. Este modo no tiene una receta AURA validada.",
  "article": "Artículo técnico de AURA",
  "historical": "Paquetes anteriores de temas C13",
  "legacy": "Los ZIP de temas Zelyonaya_1 contienen BIN anteriores para C13, no firmware C14. Los recursos de pantalla se instalan por separado.",
  "aura": "AURA combina Pressure Advance con suavizado triangular centrado y ejecución dedicada del extrusor, usando Fixed-Time Motion e Input Shaping de Marlin. Es opcional y está OFF por defecto; los builds ON solo están disponibles para C13 SD independiente, Pure OctoPrint y EVA01 compatibles. C14 y SD/host combinado no admiten AURA. Calibra la extrusión y PA para el build elegido."
 },
 "ru": {
  "downloads": "Прошивка по плате и варианту",
  "selection": "Выберите точную плату, вариант и файл AURA OFF/ON. В исходниках AURA по умолчанию выключена. Сборки C14 не включают AURA; их аппаратная проверка ещё ожидается. Перед установкой проверьте контрольную сумму релиза.",
  "held": "C13 Host + SD: исходники доступны, но нового BIN нет, поскольку утверждённая стандартная конфигурация превышает лимит памяти. Для этого режима нет проверенной конфигурации AURA.",
  "article": "Техническая статья об AURA",
  "historical": "Прежние пакеты тем C13",
  "legacy": "ZIP с темами Zelyonaya_1 содержат старые BIN для C13, а не C14. Ресурсы экрана устанавливаются отдельно.",
  "aura": "AURA сочетает Pressure Advance с центрированным треугольным сглаживанием и отдельным исполнением экструдера, используя Marlin Fixed-Time Motion и Input Shaping. Функция необязательна и по умолчанию выключена; сборки ON доступны только для поддерживаемых C13 SD, Pure OctoPrint и EVA01. C14 и совмещённый режим SD/host не поддерживают AURA. Настройте экструзию и PA для выбранной сборки."
 }
};
function publishedPackages(){
 const c=rolloutCopy[lang],rows=releaseDownloads.filter(r=>r.mode===mode);
 return `<div class="simple-note published-packages"><strong>${esc(c.downloads)}</strong><p>${esc(c.selection)}</p><ul>${rows.map(r=>`<li data-download-board="${r.board}" data-download-aura="${r.aura?'on':'off'}">${link(r.url,`${r.board} · ${r.distribution} · ${r.role==='eva'?'EVA01':r.mode==='only'?'Pure OctoPrint':r.mode==='sd'?'SD':'Host + SD'} · AURA ${r.aura?'ON':'OFF'}`)} <code>${esc(r.filename)}</code></li>`).join('')}</ul>${mode==='host'?`<p>${esc(c.held)}</p>`:''}${mode==='only'?`<p>${esc(c.legacy)} ${link(URLS.themeReleases,c.historical)}</p>`:''}<p>${esc(tr('tftSeparation'))}</p></div>`;
}
function preparedReleaseNote(key){
 if(releasePublication[key]!==true)return '';
 const value=preparedReleaseCopy[lang][key];
 return `<div class="simple-note release-feature" data-release-feature="${key}"><strong>${esc(value.title)}</strong><p>${esc(value.body)}${key==='aura'?` ${link(URLS.aura,rolloutCopy[lang].article)}`:''}</p></div>`;
}
function pressureAdvanceWarning(){return releasePublication.pressureAdvance?preparedReleaseCopy[lang].pressureAdvance.body:tr('linearAdvanceWarning')}

/* Accurate LCD menu paths from Marlin/src/lcd/dwin/creality/dwin.cpp.
 * Labels intentionally stay in English because that is what the printer displays.
 * Local videos live in website/assets/screens/<id>.mp4. Other cards use a
 * local PNG, an existing project GIF, or a clearly marked placeholder. */
const screenGuides = {
 basics: [
  {id:'auto-z',paths:[['Leveling','Start Auto Z-Offset']],demo:'LevelingMenu.gif'},
  {id:'bed-leveling',paths:[['Leveling','Start Bed Leveling']],demo:'LevelingMenu.gif'},
  {id:'e-steps',paths:[['Control','Motion','Steps/mm','Steps/mm E']],video:'e-steps.mp4'},
  {id:'motion',paths:[['Control','Motion','Max Speed'],['Control','Motion','Max Acceleration']],video:'motion.mp4'}
 ],
 extras: [
  {id:'display-settings',paths:[['Prepare','Display Settings']],demo:'DisplayMenu.gif',optional:false},
  {id:'filament-change',paths:[['M600']],command:true,image:'filament-change-collage.svg',collage:true,optional:false},
  {id:'bed-map',paths:[['Leveling','Bed Level Map']],video:'bed-map.mp4',optional:true},
  {id:'custom-extrude',paths:[['Prepare','Custom Extrude']],demo:'CExtrude.gif',optional:true},
  {id:'homing-height',paths:[['Prepare','Homing Height(mm)']],demo:'ZHeight.gif',optional:true},
  {id:'preheat-labels',paths:[['Prepare','Preheat PETG / ABS']],demo:'PreheatLabels.gif',optional:true},
  {id:'skew-correction',paths:[['Control','Motion','Skew Correction']],demo:'SkewFactor.gif',optional:true},
  {id:'legacy-shaping',paths:[['Control','Motion','Input Shaping']],demo:'InputShaping.gif',optional:true},
  {id:'power-loss',paths:[['Control','Power-loss recovery']],video:'power-loss.mp4',optional:true}
 ]
};
const menuCopy = {
 es:{
  menuPath:'RUTA EN LA PANTALLA',commandLabel:'COMANDO DE ACTIVACIÓN',optional:'SI SE HABILITÓ',visual:'Vista real del proyecto',openPhoto:'Ampliar vista',missing:'CAPTURA PENDIENTE',missingDesc:'Añade una foto de este menú en la carpeta de capturas.',photoNote:'Las demostraciones combinan GIF del proyecto y videos reales de los menús. Pulsa una vista para ampliarla.',
  extraRows:[
   ['Ajustes de pantalla','Activa o silencia el sonido. Si habilitaste el control de brillo, también podrás ajustar su intensidad y atenuación.'],
   ['Cambio de filamento (M600)','Cuando la impresión recibe M600, Marlin la pausa y abre Filament change. La pantalla guía la descarga del filamento usado; después pide insertar el nuevo y pulsar la perilla para continuar. Al terminar la purga, elige Purge more si aún quedan restos del material anterior o Resume para reanudar la impresión.'],
   ['Mapa visual de la cama','Consulta la forma de la superficie y sus colores. Este mapa es informativo; no realiza la nivelación por sí solo.'],
   ['Extrusión personalizada','Pide una cantidad concreta de filamento desde la pantalla, con la boquilla previamente caliente.'],
   ['Altura después del Home','Ajusta la altura Z mostrada después de realizar Home cuando esta opción adicional está disponible.'],
   ['Precalentamiento PETG y ABS','Accede a perfiles adicionales de calentamiento cuando fueron incluidos al crear el firmware.'],
   ['Corrección de Skew','Ajusta la corrección geométrica cuando activaste este menú en tu compilación.'],
   ['Input Shaping clásico','Este menú aparece solo con el sistema clásico M593. No configura FT_Motion, que utiliza M493.'],
   ['Recuperación tras corte de energía','Solo sirve para impresiones desde la SD y requiere habilitar recuperación y su menú al compilar.']
  ]
 },
 en:{
  menuPath:'LCD MENU PATH',commandLabel:'ACTIVATION COMMAND',optional:'IF ENABLED',visual:'Real project view',openPhoto:'Enlarge view',missing:'SCREENSHOT NEEDED',missingDesc:'Add a photo of this menu to the screenshots folder.',photoNote:'Demonstrations include project GIFs and real menu videos. Select a preview to enlarge it.',
  extraRows:[
   ['Display settings','Mute or enable sound. With brightness control enabled, you can also adjust brightness and dimming.'],
   ['Filament change (M600)','When a print receives M600, Marlin pauses it and opens Filament change. The display guides you through unloading the old filament, then asks you to insert the new filament and press the knob to continue. After purging, choose Purge more if any old material remains, or Resume to continue the print.'],
   ['Visual bed map','Inspect the bed surface and its colors. The map is informative; it does not perform leveling itself.'],
   ['Custom extrusion','Request a specific filament length from the LCD after heating the nozzle.'],
   ['Homing height','Adjust the Z height shown after homing when this extra option is built in.'],
   ['PETG and ABS preheat','Access additional material preheat profiles when they were included in your firmware build.'],
   ['Skew correction','Adjust geometry correction when this menu was enabled in your build.'],
   ['Classic Input Shaping','This menu is for classic M593 only. It does not configure FT_Motion, which uses M493.'],
   ['Power-loss recovery','Works only for SD prints and requires the recovery feature and menu to be enabled at build time.']
  ]
 },
 ru:{
  menuPath:'ПУТЬ НА ЭКРАНЕ',commandLabel:'КОМАНДА ЗАПУСКА',optional:'ЕСЛИ ВКЛЮЧЕНО',visual:'Настоящий экран проекта',openPhoto:'Увеличить',missing:'НУЖЕН СНИМОК',missingDesc:'Добавьте фотографию этого меню в папку снимков экрана.',photoNote:'Демонстрации включают GIF проекта и настоящие видео меню. Нажмите на предпросмотр, чтобы увеличить его.',
  extraRows:[
   ['Настройки экрана','Включите или выключите звук. При наличии функции яркости можно менять яркость и затемнение.'],
   ['Смена филамента (M600)','При получении M600 Marlin приостанавливает печать и открывает Filament change. Экран показывает выгрузку старого филамента, затем просит вставить новый и нажать ручку для продолжения. После продувки выберите Purge more, если остались следы старого материала, или Resume, чтобы продолжить печать.'],
   ['Карта поверхности стола','Посмотрите форму стола и цветовую карту. Просмотр не запускает выравнивание.'],
   ['Настройка экструзии','Подавайте выбранную длину филамента через меню, предварительно нагрев сопло.'],
   ['Высота после Home','Настройте высоту Z после возврата в исходное положение, если эта функция добавлена в прошивку.'],
   ['Преднагрев PETG и ABS','Используйте дополнительные профили нагрева, если они включены в сборку.'],
   ['Коррекция перекоса','Изменяйте геометрическую компенсацию, если меню доступно в вашей сборке.'],
   ['Классический Input Shaping','Это меню относится только к M593. FT_Motion настраивается командой M493, а не здесь.'],
   ['Восстановление после сбоя питания','Доступно лишь для печати с SD и требует включения функции и меню при сборке.']
  ]
 }
};

const modes = {
 only: {title:'introOnly',desc:'introOnlyDesc',note:'introOnlyNote',selection:'selectionOnly',branches:['c13_pure_octoprint','c13_octorpint_cleanu_eva01','c14_pure_octoprint'],dev:false},
 sd: {title:'introSd',desc:'introSdDesc',note:'introSdNote',selection:'selectionSd',branches:['c13_sd','c14_sd'],dev:false},
 host: {title:'introHost',desc:'introHostDesc',note:'introHostNote',selection:'selectionHost',branches:['c13_octoprint','c14_octoprint'],dev:false}
};

// Keep metadata and translated rows paired when a print mode excludes a card.
menuCopy.en.extraRows[8][1]="Works only for printer SD jobs; it is optional and OFF by default. Recovery and its menu must be enabled at build time. Streamed host jobs are not recovered by SD PLR.";
translations.en.installSteps[4][1]="Check that the printer starts and responds. Preserve your measured calibration and review saved settings before re-leveling and testing a first layer. A version-name change alone does not require an EEPROM reset.";
menuCopy.es.extraRows[8][1]="Solo sirve para trabajos desde la SD de la impresora; es opcional y está OFF por defecto. La recuperación y su menú se habilitan al compilar. PLR SD no recupera trabajos enviados por el host.";
translations.es.installSteps[4][1]="Comprueba que inicia y responde. Conserva tus calibraciones medidas y revisa los ajustes guardados antes de nivelar y probar una primera capa. Un cambio de nombre de versión no exige restablecer EEPROM.";
menuCopy.ru.extraRows[8][1]="Работает только для заданий с SD принтера; функция необязательна и по умолчанию OFF. Восстановление и меню включаются при сборке. SD PLR не восстанавливает задания, передаваемые хостом.";
translations.ru.installSteps[4][1]="Проверьте запуск и отклик принтера. Сохраните измеренную калибровку и проверьте настройки перед выравниванием и первым слоем. Одно изменение названия версии не требует сброса EEPROM.";

let lang='es',mode='sd';
const $=(s)=>document.querySelector(s);
const tr=(k)=>translations[lang][k]??translations.es[k]??k;
const esc=(s)=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const link=(href,label,style='')=>`<a class="action-link ${style}" href="${href}" target="_blank" rel="noopener noreferrer">${esc(label)} <span aria-hidden="true">↗</span></a>`;
const section=(id,n,title,lead,content,kind='common')=>`<section id="${id}" class="content-section"><div class="section-topline"><span class="section-number">${String(n).padStart(2,'0')}</span><span class="section-label">${esc(tr(kind==='common'?'commonLabel':kind==='only'?'onlyLabel':'hostLabel'))}</span></div><h2>${esc(tr(title))}</h2><p class="lead">${esc(tr(lead))}</p>${content}</section>`;
const readingProgress=$('#reading-progress');
const progressLabels={es:'Progreso de lectura',en:'Reading progress',ru:'Прогресс чтения'};
let progressFrame=0;
function updateReadingProgress(){
 progressFrame=0;
 const scrollable=document.documentElement.scrollHeight-document.documentElement.clientHeight;
 const value=scrollable>0?Math.max(0,Math.min(1,window.scrollY/scrollable)):0;
 readingProgress.firstElementChild.style.transform=`scaleX(${value})`;
 readingProgress.setAttribute('aria-valuenow',String(Math.round(value*100)));
}
function scheduleProgress(){
 if(!progressFrame)progressFrame=requestAnimationFrame(updateReadingProgress);
}
window.addEventListener('scroll',scheduleProgress,{passive:true});
window.addEventListener('resize',scheduleProgress);
window.addEventListener('load',scheduleProgress);
if('ResizeObserver' in window)new ResizeObserver(scheduleProgress).observe(document.body);
const revealObserver='IntersectionObserver' in window?new IntersectionObserver(entries=>{
 entries.forEach(entry=>{
  if(!entry.isIntersecting)return;
  entry.target.classList.remove('reveal-pending');
  revealObserver.unobserve(entry.target);
 });
}):null;
function prepareReveals(){
 if(!revealObserver)return;
 revealObserver.disconnect();
 $('#guide-content').querySelectorAll('.content-section').forEach(section=>{
  if(section.getBoundingClientRect().top>=window.innerHeight){
   section.classList.add('reveal-pending','reveal-ready');
   revealObserver.observe(section);
  }
 });
}
function screenshotCard(item){
 const t=menuCopy[lang];
 const local=`assets/screens/${item.image||item.id+'.png'}`;
 const fallback=item.demo?`https://raw.githubusercontent.com/navaismo/Marlin_bugfix_2.1_E3V3SE/c13_sd/media/${item.demo}`:'';
 if(item.video)return `<div class="menu-photo"><button class="menu-photo-preview" type="button" aria-label="${esc(t.openPhoto)}" aria-haspopup="dialog"><video class="menu-photo-video" autoplay loop muted playsinline width="100%" preload="metadata" aria-label="${esc(t.visual)}: ${esc(item.id)}"><source src="assets/screens/${esc(item.video)}" type="video/mp4"></video></button><div class="menu-photo-empty" hidden><span aria-hidden="true">▧</span><strong>${esc(t.missing)}</strong><small>${esc(t.missingDesc)}</small></div><button class="menu-photo-open" type="button" aria-haspopup="dialog" hidden>${esc(t.openPhoto)} ↗</button></div>`;
 // Local screenshot is preferred. A verified source GIF is the fallback when available.
 return `<div class="menu-photo"><button class="menu-photo-preview" type="button" aria-label="${esc(t.openPhoto)}" aria-haspopup="dialog"><img class="menu-photo-img${item.collage?' menu-collage-img':''}" src="${local}" data-fallback="${fallback}" alt="${esc(t.visual)}: ${esc(item.id)}" loading="lazy"></button><div class="menu-photo-empty" hidden><span aria-hidden="true">▧</span><strong>${esc(t.missing)}</strong><small>${esc(t.missingDesc)}</small></div><button class="menu-photo-open" type="button" aria-haspopup="dialog" hidden>${esc(t.openPhoto)} ↗</button></div>`;
}
function lcdPaths(item){return `<div class="menu-location"><span class="menu-location-title">⌖ ${esc(item.command?menuCopy[lang].commandLabel:menuCopy[lang].menuPath)}</span>${item.paths.map(path=>`<div class="menu-breadcrumb">${path.map((bit,i)=>`<span>${esc(bit)}</span>${i<path.length-1?'<b aria-hidden="true">›</b>':''}`).join('')}</div>`).join('')}</div>`}
function menuRows(items,info,basics=false){return `<div class="menu-guide-list">${items.map((item,i)=>{const [emoji,title,desc,tip]=basics?info[i]:['',...info[i],''];return `<article class="menu-guide-card" data-menu-id="${esc(item.id)}"><div class="menu-guide-copy"><div class="menu-guide-heading">${basics?`<span class="guide-emoji" aria-hidden="true">${emoji}</span>`:''}<div><h3>${esc(title)}</h3>${item.optional?`<span class="guide-optional">${esc(menuCopy[lang].optional)}</span>`:''}</div></div><p>${esc(desc)}</p>${lcdPaths(item)}${basics&&tip?`<div class="menu-guide-tip">↳ ${esc(tip)}</div>`:''}</div>${screenshotCard(item)}</article>`}).join('')}</div>`}
function wireMenuScreens(){
 $('#guide-content').querySelectorAll('.menu-photo-img').forEach(img=>{
  let fallbackUsed=false;
  const photo=img.closest('.menu-photo');
  const preview=photo.querySelector('.menu-photo-preview');
  const open=photo.querySelector('.menu-photo-open');
  const empty=photo.querySelector('.menu-photo-empty');
  const placeholder=()=>{preview.hidden=true;open.hidden=true;empty.hidden=false};
  const show=()=>{preview.hidden=false;open.hidden=false;empty.hidden=true};
  img.addEventListener('error',()=>{if(!fallbackUsed && img.dataset.fallback){fallbackUsed=true;img.src=img.dataset.fallback}else placeholder()});
  img.addEventListener('load',show);
  if(img.complete){if(img.naturalWidth)show();else if(img.src){if(img.dataset.fallback){fallbackUsed=true;img.src=img.dataset.fallback}else placeholder()}}
 });
 $('#guide-content').querySelectorAll('.menu-photo-video').forEach(video=>{
  const photo=video.closest('.menu-photo');
  const preview=photo.querySelector('.menu-photo-preview');
  const open=photo.querySelector('.menu-photo-open');
  const empty=photo.querySelector('.menu-photo-empty');
  const placeholder=()=>{preview.hidden=true;open.hidden=true;empty.hidden=false};
  const show=()=>{preview.hidden=false;open.hidden=false;empty.hidden=true};
  video.muted=true;
  video.addEventListener('loadeddata',show);
  video.addEventListener('error',placeholder);
  video.querySelector('source').addEventListener('error',placeholder);
  if(video.readyState>=2)show();else if(video.error)placeholder();
 });
}

function cards(data){return `<div class="cal-grid">${data.map(([emoji,title,desc,tip])=>`<article class="info-card"><div class="card-emoji" aria-hidden="true">${emoji}</div><h3>${esc(title)}</h3><p>${esc(desc)}</p><span class="tip">↳ ${esc(tip)}</span></article>`).join('')}</div>`}
function steps(data,links={}){return `<div class="steps">${data.map(([title,desc,emoji],i)=>`<div class="step"><span class="step-index">${i+1}</span><div class="step-body"><h3>${esc(title)}</h3><p>${esc(desc)}</p>${links[i]||''}</div>${emoji?`<span class="step-art" aria-hidden="true">${emoji}</span>`:''}</div>`).join('')}</div>`}
function note(text,warn=false){return `<p class="${warn?'notice warn':'simple-note'}">${esc(text)}</p>`}
function mount(){
 document.documentElement.lang=lang;
 readingProgress.setAttribute('aria-label',progressLabels[lang]);
 updateThemeButton();
 document.querySelectorAll('[data-i18n]').forEach(el=>{
  const key=el.dataset.i18n;
  const translation=translations[lang][key]??translations.es[key];
  if(translation==null)return;
  if(key==='heroTitle')el.innerHTML=translation;else el.textContent=translation;
 });
 document.querySelectorAll('[data-i18n-aria]').forEach(el=>{const value=translations[lang][el.dataset.i18nAria]??translations.es[el.dataset.i18nAria];if(value!=null)el.setAttribute('aria-label',value)});
 document.querySelectorAll('[data-lang]').forEach(el=>{let active=el.dataset.lang===lang;el.classList.toggle('active',active);el.setAttribute('aria-pressed',active?'true':'false')});
 document.querySelectorAll('[data-mode]').forEach(el=>{let active=el.dataset.mode===mode;el.setAttribute('aria-selected',active?'true':'false');el.tabIndex=active?0:-1});
 const m=modes[mode];$('#selection-hint').textContent=tr(m.selection);
 $('#guide').setAttribute('aria-labelledby',`tab-${mode}`);
 const intro=`<div class="mode-intro"><div class="mode-intro-top"><span class="version-eyebrow">${esc(tr('sectionIntro'))}</span><span class="status-pill ${m.dev?'warning':''}">${esc(tr(m.dev?'statusDev':'statusStable'))}</span></div><h2>${esc(tr(m.title))}</h2><p>${esc(tr(m.desc))}</p>${mode==='only'?`<div class="memory-spotlight"><span class="memory-spotlight-icon" aria-hidden="true">✦</span><div><strong>${esc(tr('onlyMemoryTitle'))}</strong><p>${esc(tr('onlyMemoryDesc'))}</p></div></div>`:''}<div class="branch-row"><span>${esc(tr('branchLabel'))}</span>${m.branches.map(b=>`<a href="${URLS.branches+b}" target="_blank" rel="noopener noreferrer">${b} ↗</a>`).join('')}</div><div class="notice ${m.dev?'warn':''}"><strong>ⓘ</strong> ${esc(tr(m.note))}</div></div>`;
 let n=0;let html=intro+variantSelection();let toc=[];
 const add=(id,title,lead,body,kind='common')=>{n++;toc.push([id,tr(title)]);html+=section(id,n,title,lead,body,kind)};
 add('installation','installTitle','installLead',steps(tr('installSteps'),{3:link(URLS.flashing,tr('flashingLink'))})+`<div class="linkbar">${link(mode==='only'?URLS.onlyReleases:URLS.releases,tr('releasesButton'),'primary')}${link(URLS.actions,tr('buildButton'))}${link(URLS.wiki,tr('wikiButton'))}</div>${note(tr('releaseCaution'),true)}${note(tr('installFoot'))}${publishedPackages()}${note(tr('buildChoiceNote'))}${preparedReleaseNote('profiles')}`);
 add('first-steps','basicsTitle','basicsLead',menuRows(screenGuides.basics,tr('basics'),true)+note(menuCopy[lang].photoNote)+note(tr('basicsFoot'))+note(tr('calibrationKeep'))+note(tr('calibrationFailure'))+preparedReleaseNote('autoOffsetRecovery')+`<p class="notice critical">${esc(pressureAdvanceWarning())}</p>`);
 const visibleExtras=screenGuides.extras.map((item,i)=>({item,copy:menuCopy[lang].extraRows[i]})).filter(row=>mode!=='only'||row.item.id!=='power-loss');
 add('menus','extrasTitle','extrasLead',menuRows(visibleExtras.map(row=>row.item),visibleExtras.map(row=>row.copy))+note(tr('extrasFoot'))+note(tr('captureScope'))+preparedReleaseNote('aura'));
 const thumbnailImage=mode==='only'?'assets/octoprint-thumbnail.jpg':'https://raw.githubusercontent.com/navaismo/Octoprint-LCD_E3V3SE/main/media/Prev.jpg';
 const sdInstructions=`<h3>${esc(tr('thumbSdTitle'))}</h3><p>${esc(tr('thumbSdDesc'))}</p><div class="linkbar">${link(URLS.script,tr('thumbAction'))}</div>`;
 const hostInstructions=`<h3>${esc(tr('thumbHostTitle'))}</h3><p>${esc(tr(mode==='only'?'thumbHostV2':'thumbHostV1'))}</p><div class="linkbar">${link(URLS.m73,tr('thumbM73'))}</div>`;
 const thumbExplanation=mode==='host'?hostInstructions+sdInstructions:mode==='sd'?sdInstructions+`<div class="linkbar">${link(URLS.lcd,tr('relatedHostPlugin'))}</div>`:hostInstructions;
 const thumbContent=`<div class="visual-split"><div class="visual-explainer">${thumbExplanation}</div><div class="visual-preview"><img loading="lazy" src="${thumbnailImage}" alt="LCD E3V3SE thumbnail preview"/><div class="caption">${esc(tr('thumbPicture'))}</div></div></div>${note(tr('thumbFoot'))}`;
 add('thumbnails','thumbnailsTitle','thumbnailsLead',thumbContent);
 if(mode!=='sd'){
  add('octoprint','pluginsTitle','pluginsLead',steps(tr('pluginsSteps'))+note(tr('pluginsCompatibility'))+`<div class="linkbar">${link(URLS.lcd,tr('pluginLink'),'primary')}</div><div class="visual-split"><div class="visual-preview light"><img loading="lazy" src="assets/octoprint-settings.png" alt="OctoPrint LCD plugin settings"/></div><div class="visual-explainer"><h3>OctoPrint LCD E3V3SE</h3><p>${esc(tr('pluginsLead'))}</p></div></div>`,'host');
  add('input-shaping','shapingTitle','shapingLead',(mode==='only'?note(tr('shapingOnlyReady')):'')+steps(tr('shapingSteps'))+note(tr('nativePinputScope'))+note(tr('shapingFoot'))+`<div class="linkbar">${link(URLS.shaping,tr('shapingLink'),'primary')}${link(URLS.shapingReleases,tr('releasesButton'))}</div><div class="visual-split"><div class="visual-preview light"><img loading="lazy" src="https://raw.githubusercontent.com/navaismo/Octoprint-Pinput_Shaping/main/assets/ui-test-setup.png" alt="Pinput Shaping resonance test settings"/></div><div class="visual-explainer"><h3>Pinput Shaping</h3><p>${esc(tr('shapingLead'))}</p></div></div>`,'host');
 }
 if(mode==='only'){
  const skinCard=(kind,name,desc)=>`<article class="shot-card"><div class="concept-label">${esc(tr('skinConcept'))}</div><a class="skin-preview" href="assets/skin-${kind}-collage.jpg" aria-label="${esc(tr('skinOpen')+' '+name)}" data-skin-name="${esc(name)}"><img class="skin-image" loading="lazy" src="assets/skin-${kind}-collage.jpg" alt="${esc(tr('skinPhotoAlt')+' '+name)}"><span>${esc(tr('skinOpen'))} ↗</span></a><h3>${esc(name)}</h3><p>${esc(desc)}</p></article>`;
  add('skins','skinsTitle','skinsLead',`<div class="shot-grid">${skinCard('octoprint',tr('skinOctoTitle'),tr('skinOctoDesc'))}${skinCard('eva',tr('skinEvaTitle'),tr('skinEvaDesc'))}</div><div class="linkbar">${link(URLS.themeReleases,tr('skinDownload'),'primary')}</div>${note(tr('skinFoot'))}${note(tr('skinTjc'),true)}<div class="linkbar">${link(URLS.eduard,tr('skinEduardLink'))}</div>`,'only');
 }
 html+=`<section id="cacomixtle" class="content-section pad-section" aria-labelledby="pad-title"><div class="pad-showcase"><div class="pad-copy"><span class="pad-kicker"><span aria-hidden="true">✳</span> ${esc(tr('padEyebrow'))}</span><div class="pad-app-name"><img class="pad-app-icon" src="assets/cacomixtlepad-logo.png" alt="" width="64" height="64" loading="lazy"> CacomixtlePad</div><h2 id="pad-title">${esc(tr('padHighlight'))}</h2><p class="pad-lead">${esc(tr('padDesc'))}</p><div class="pad-points"><span>✓ ${esc(tr('padFeatureOne'))}</span><span>✓ ${esc(tr('padFeatureTwo'))}</span><span>✓ ${esc(tr('padFeatureThree'))}</span></div><div class="pad-actions">${link(URLS.cacomixtle,tr('padButton'),'primary')}</div></div><div class="pad-preview"><div class="pad-preview-caption"><span class="live-dot" aria-hidden="true"></span> ${esc(tr('padDemoLabel'))}</div><div class="pad-device"><div class="pad-camera" aria-hidden="true"></div><div class="pad-display"><button class="pad-demo-preview" type="button" aria-label="${esc(menuCopy[lang].openPhoto)}: CacomixtlePad" aria-haspopup="dialog" hidden><img class="pad-demo-gif" src="assets/cacomixtlepad-interfacee.gif" alt="${esc(tr('padDemoAlt'))}"></button><div class="pad-demo-placeholder"><div class="pad-play" aria-hidden="true">▶</div><strong>CacomixtlePad</strong><p>${esc(tr('padDemoHint'))}</p><code>assets/cacomixtlepad-interfacee.gif</code></div></div></div></div></div></section>`;
 toc.push(['cacomixtle','CacomixtlePad']);
 $('#guide-content').innerHTML=html;
 $('#toc-links').innerHTML=toc.map(([id,title])=>`<a href="#${id}">${esc(title)}</a>`).join('');
 wireMenuScreens();
 wirePadGif();
 prepareReveals();
 scheduleProgress();
}
const skinDialog=$('#skin-dialog');
$('#guide-content').addEventListener('click',event=>{
 const preview=event.target.closest('.skin-preview,.menu-photo-preview,.menu-photo-open,.pad-demo-preview');
 if(!preview || typeof skinDialog.showModal!=='function')return;
 event.preventDefault();
 const media=preview.matches('.menu-photo-open')?preview.closest('.menu-photo').querySelector('img,video'):preview.querySelector('img,video');
 const isVideo=media?.tagName==='VIDEO';
 if(!media||(isVideo?media.readyState<2:!media.naturalWidth))return;
 const source=media.currentSrc||media.src;
 $('#skin-dialog-title').textContent=preview.dataset.skinName||preview.closest('article')?.querySelector('h3')?.textContent||media.alt||media.getAttribute('aria-label');
 const enlarged=$('#skin-dialog-image');
 const video=$('#skin-dialog-video');
 enlarged.hidden=isVideo;
 video.hidden=!isVideo;
 if(isVideo){
  video.muted=true;
  video.src=source;
 }else{
  enlarged.src=source;
  enlarged.alt=media.alt;
  enlarged.classList.toggle('animated-preview',new URL(source,location.href).pathname.toLowerCase().endsWith('.gif'));
 }
 const original=$('#skin-dialog-original');
 original.href=source;
 original.hidden=!preview.matches('.skin-preview');
 skinDialog.showModal();
 if(isVideo)video.play().catch(()=>{});
});
$('#skin-dialog-close').addEventListener('click',()=>skinDialog.close());
skinDialog.addEventListener('close',()=>{
 const video=$('#skin-dialog-video');
 video.pause();
 video.removeAttribute('src');
 video.load();
});
function wirePadGif(){
 const img=$('#guide-content .pad-demo-gif');
 if(!img)return;
 const preview=img.closest('.pad-demo-preview');
 const empty=img.closest('.pad-display').querySelector('.pad-demo-placeholder');
 img.addEventListener('load',()=>{preview.hidden=false;empty.hidden=true});
 img.addEventListener('error',()=>{preview.hidden=true;empty.hidden=false});
 if(img.complete&&img.naturalWidth){preview.hidden=false;empty.hidden=true}
}
function switchMode(value,focus=false){if(!modes[value])return;mode=value;mount();try{let u=new URL(location.href);u.searchParams.set('mode',mode);history.replaceState(null,'',u.pathname+u.search+u.hash)}catch{}if(focus)$('#guide').focus({preventScroll:true})}
function switchLanguage(value){if(!translations[value])return;lang=value;try{localStorage.setItem('guide_lang',lang)}catch{}mount()}
const themeLabels={
 es:{light:'Cambiar al tema claro',dark:'Cambiar al tema oscuro'},
 en:{light:'Switch to light theme',dark:'Switch to dark theme'},
 ru:{light:'Включить светлую тему',dark:'Включить тёмную тему'}
};
const themeButton=$('#theme-toggle');
const darkTheme=$('#dark-theme');
let theme='dark';
let desiredTheme=theme;
let themeTransition=null;
function updateThemeButton(){
 const next=theme==='dark'?'light':'dark';
 const label=themeLabels[lang][next];
 themeButton.setAttribute('aria-label',label);
 themeButton.title=label;
 themeButton.firstElementChild.textContent=next==='light'?'☀':'☾';
}
function setTheme(value){
 theme=value;
 darkTheme.disabled=theme==='light';
 document.documentElement.dataset.theme=theme;
 document.querySelector('meta[name="theme-color"]').content=theme==='dark'?'#081321':'#ffffff';
 updateThemeButton();
}
themeButton.addEventListener('click',()=>{
 desiredTheme=desiredTheme==='dark'?'light':'dark';
 try{localStorage.setItem('guide_theme',desiredTheme)}catch(error){console.warn('Unable to save theme preference:',error)}
 if(themeTransition)themeTransition.skipTransition();
 if(typeof document.startViewTransition!=='function'||document.visibilityState!=='visible'||window.matchMedia('(prefers-reduced-motion: reduce)').matches){
  setTheme(desiredTheme);
  return;
 }
 const rect=themeButton.getBoundingClientRect();
 const x=rect.left+rect.width/2;
 const y=rect.top+rect.height/2;
 const radius=Math.hypot(Math.max(x,window.innerWidth-x),Math.max(y,window.innerHeight-y));
 document.documentElement.style.setProperty('--theme-wave-x',`${x}px`);
 document.documentElement.style.setProperty('--theme-wave-y',`${y}px`);
 document.documentElement.style.setProperty('--theme-wave-radius',`${radius}px`);
 const transition=document.startViewTransition(()=>setTheme(desiredTheme));
 themeTransition=transition;
 transition.ready.catch(error=>{
  if(error.name!=='AbortError'&&error.name!=='InvalidStateError')console.warn('Theme transition could not start:',error);
 });
 transition.finished.then(()=>{if(themeTransition===transition)themeTransition=null},error=>{
  if(themeTransition===transition)themeTransition=null;
  console.warn('Theme transition failed:',error);
 });
});
document.querySelectorAll('[data-lang]').forEach(b=>b.addEventListener('click',()=>switchLanguage(b.dataset.lang)));
document.querySelectorAll('[data-mode]').forEach(b=>b.addEventListener('click',()=>switchMode(b.dataset.mode,false)));
const tabs=Array.from(document.querySelectorAll('[data-mode]'));
tabs.forEach((tab,i)=>tab.addEventListener('keydown',event=>{let offset=event.key==='ArrowRight'?1:event.key==='ArrowLeft'?-1:0;if(!offset)return;event.preventDefault();let next=tabs[(i+offset+tabs.length)%tabs.length];switchMode(next.dataset.mode);next.focus()}));
try{const saved=localStorage.getItem('guide_lang');if(translations[saved])lang=saved;else if(navigator.language?.toLowerCase().startsWith('ru'))lang='ru';else if(navigator.language?.toLowerCase().startsWith('en'))lang='en'}catch{}
try{const saved=localStorage.getItem('guide_theme');if(saved==='light'||saved==='dark')theme=saved}catch(error){console.warn('Unable to read theme preference:',error)}
desiredTheme=theme;
setTheme(theme);
const selected=new URLSearchParams(location.search).get('mode');if(modes[selected])mode=selected;
mount();
