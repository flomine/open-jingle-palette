# SPDX-License-Identifier: GPL-3.0-or-later
"""The words of the website, in the four languages of the documentation."""

LANGS = ("en", "fr", "es", "pt", "hu")  # the order of the language links

TEXT = {
    "en": {
        "lang": "en", "locale": "en_US", "name": "English",
        "home": "Home", "manual": "User guide", "features": "Features", "roadmap": "Roadmap",
        "build": "Building", "download": "Download",
        "menu": "Menu", "search": "Search the guide", "no_results": "Nothing found.",
        "on_this_page": "On this page", "language": "Language",
        "tagline": "Instant sound player for radio, theatre and live shows",
        "description": "Free cart machine for Linux, Windows and macOS: jingles, beds, effects and music, "
                       "each started at a single touch. Cue list, linked sounds, effects, MIDI.",
        "lede": "Jingles, beds, sound effects and music, each started at a single touch. "
                "Free software for Linux, Windows and macOS.",
        "cta": "Download", "cta_os": "Download for {os}", "cta_guide": "Read the guide",
        "version_line": "Version {version}, {date}", "other_systems": "Other systems and files",
        "release_notes": "Release notes",
        "who": "Who is it for?",
        "cards": [
            ("Radio studios", "Jingles, beds and liners on air, time announce, auto mix between jingles "
                              "and output for a streaming encoder."),
            ("Theatre and live shows", "Sound effects and ambiences cued from the wings, with instant start, "
                                       "fades and loops. A cue list run with one GO button, linked sounds."),
            ("Events and more", "Walk-on music, applause, buzzers and stingers for events, sports, schools, "
                                "podcasts and quizzes."),
        ],
        "highlights": "What it does",
        "points": [
            ("Large buttons", "Palettes of large buttons that work with a mouse, a keyboard, a touch screen "
                              "or a MIDI controller."),
            ("Instant start", "Almost any audio format, sounds keep playing across palettes, "
                              "auto mix, auto repeat and touch play."),
            ("Effects heard live", "Volume, equalizer, filters, echo, reverb, compressor, distortion, "
                                   "tempo and pitch, for each button."),
            ("Cue list and projects", "Run a show with one GO button, start a whole scene with linked sounds, "
                                      "keep one project file per show with its sounds."),
            ("Only what you need", "Hide the parts of the program you do not use, in the settings."),
            ("Imports Jingle Palette", "Palettes made with the original Jingle Palette open as they are. "
                                       "Eight interface languages."),
        ],
        "screens": "Light and dark colour schemes",
        "languages": "Interface languages",
        "languages_text": "The program starts in the language of the system, or in the one chosen in the settings.",
        "free": "Free and open",
        "free_text": "Open Jingle Palette is free software under the GNU GPL. It is a C++/Qt rewrite of "
                     "Jingle Palette, a Visual Basic 6 program for Windows. The source code, the issue tracker "
                     "and the discussions are on GitHub.",
        "source": "Source code",
        "latest": "Latest version", "released": "Released on {date}", "all_versions": "All versions",
        "recommended": "For your system", "offline": "The list of files could not be loaded; "
                                                      "see the releases page.",
        "mb": "MB", "beta": "beta",
        "kinds": {"windows-installer": "Installer (.exe)", "windows-portable": "Portable version (.zip)",
                  "linux-appimage": "AppImage", "linux-flatpak": "Flatpak",
                  "macos-dmg": "Disk image (.dmg)"},
        "not_found": "Page not found", "not_found_text": "This page does not exist. Go back to the home page.",
    },
    "fr": {
        "lang": "fr", "locale": "fr_FR", "name": "Français",
        "home": "Accueil", "manual": "Mode d'emploi", "features": "Fonctions", "roadmap": "Feuille de route",
        "build": "Compilation", "download": "Télécharger",
        "menu": "Menu", "search": "Chercher dans le mode d'emploi", "no_results": "Rien trouvé.",
        "on_this_page": "Sur cette page", "language": "Langue",
        "tagline": "Lecteur de sons instantané pour la radio, le théâtre et le spectacle vivant",
        "description": "Lecteur de jingles libre pour Linux, Windows et macOS : jingles, nappes, effets et "
                       "musiques, chacun lancé d'une seule touche. Conduite, sons liés, effets, MIDI.",
        "lede": "Jingles, nappes, effets sonores et musiques, chacun lancé d'une seule touche. "
                "Logiciel libre pour Linux, Windows et macOS.",
        "cta": "Télécharger", "cta_os": "Télécharger pour {os}", "cta_guide": "Lire le mode d'emploi",
        "version_line": "Version {version}, {date}", "other_systems": "Autres systèmes et fichiers",
        "release_notes": "Notes de version",
        "who": "Pour qui ?",
        "cards": [
            ("Studios de radio", "Jingles, nappes et virgules à l'antenne, annonce de l'heure, enchaînement "
                                 "automatique et sortie vers un encodeur de diffusion."),
            ("Théâtre et spectacle vivant", "Effets et ambiances lancés depuis les coulisses, avec départ "
                                            "immédiat, fondus et boucles. Une conduite jouée avec un seul "
                                            "bouton GO, des sons liés."),
            ("Événements et plus", "Musiques d'entrée, applaudissements, buzzers et virgules pour les "
                                   "événements, le sport, l'école, les podcasts et les quiz."),
        ],
        "highlights": "Ce qu'il fait",
        "points": [
            ("De grands boutons", "Des palettes de grands boutons, utilisables à la souris, au clavier, "
                                  "à l'écran tactile ou avec un contrôleur MIDI."),
            ("Départ immédiat", "Presque tous les formats audio, les sons continuent de jouer quand on change "
                                "de palette, enchaînement et répétition automatiques."),
            ("Des effets entendus en direct", "Volume, égaliseur, filtres, écho, réverbération, compresseur, "
                                              "distorsion, tempo et hauteur, pour chaque bouton."),
            ("Conduite et projets", "Jouer un spectacle avec un seul bouton GO, lancer toute une scène avec "
                                    "les sons liés, un fichier de projet par spectacle avec ses sons."),
            ("Seulement ce qu'il vous faut", "Masquez dans les réglages les parties du programme "
                                             "que vous n'utilisez pas."),
            ("Importe Jingle Palette", "Les palettes de l'original Jingle Palette s'ouvrent telles quelles. "
                                       "Interface en huit langues."),
        ],
        "screens": "Thèmes clair et sombre",
        "languages": "Langues de l'interface",
        "languages_text": "Le programme démarre dans la langue du système, ou dans celle choisie dans les réglages.",
        "free": "Libre et ouvert",
        "free_text": "Open Jingle Palette est un logiciel libre sous licence GNU GPL. C'est une réécriture "
                     "en C++/Qt de Jingle Palette, un programme Visual Basic 6 pour Windows. Le code source, "
                     "le suivi des problèmes et les discussions sont sur GitHub.",
        "source": "Code source",
        "latest": "Dernière version", "released": "Publiée le {date}", "all_versions": "Toutes les versions",
        "recommended": "Pour votre système", "offline": "La liste des fichiers n'a pas pu être chargée ; "
                                                          "voyez la page des versions.",
        "mb": "Mo", "beta": "bêta",
        "kinds": {"windows-installer": "Installateur (.exe)", "windows-portable": "Version portable (.zip)",
                  "linux-appimage": "AppImage", "linux-flatpak": "Flatpak",
                  "macos-dmg": "Image disque (.dmg)"},
        "not_found": "Page introuvable", "not_found_text": "Cette page n'existe pas. Retournez à l'accueil.",
    },
    "es": {
        "lang": "es", "locale": "es_ES", "name": "Español",
        "home": "Inicio", "manual": "Guía de uso", "features": "Funciones", "roadmap": "Hoja de ruta",
        "build": "Compilación", "download": "Descargar",
        "menu": "Menú", "search": "Buscar en la guía", "no_results": "No se encontró nada.",
        "on_this_page": "En esta página", "language": "Idioma",
        "tagline": "Reproductor de sonidos instantáneo para radio, teatro y espectáculos en vivo",
        "description": "Reproductor de jingles libre para Linux, Windows y macOS: jingles, fondos, efectos y "
                       "música, cada uno con un solo toque. Lista de cues, sonidos enlazados, efectos, MIDI.",
        "lede": "Jingles, fondos, efectos de sonido y música, cada uno con un solo toque. "
                "Software libre para Linux, Windows y macOS.",
        "cta": "Descargar", "cta_os": "Descargar para {os}", "cta_guide": "Leer la guía",
        "version_line": "Versión {version}, {date}", "other_systems": "Otros sistemas y archivos",
        "release_notes": "Notas de la versión",
        "who": "¿Para quién es?",
        "cards": [
            ("Estudios de radio", "Jingles, fondos y cortinillas al aire, señal horaria, mezcla automática "
                                  "entre jingles y salida para un codificador de streaming."),
            ("Teatro y espectáculos en vivo", "Efectos y ambientes lanzados desde bambalinas, con inicio "
                                              "inmediato, fundidos y bucles. Una lista de cues con un solo "
                                              "botón GO, sonidos enlazados."),
            ("Eventos y más", "Música de entrada, aplausos, zumbadores y cortinillas para eventos, deporte, "
                              "escuelas, pódcast y concursos."),
        ],
        "highlights": "Qué hace",
        "points": [
            ("Botones grandes", "Paletas de botones grandes que se usan con ratón, teclado, pantalla "
                                "táctil o un controlador MIDI."),
            ("Inicio inmediato", "Casi cualquier formato de audio, los sonidos siguen sonando al cambiar "
                                 "de paleta, mezcla y repetición automáticas."),
            ("Efectos en directo", "Volumen, ecualizador, filtros, eco, reverberación, compresor, "
                                   "distorsión, tempo y tono, para cada botón."),
            ("Lista de cues y proyectos", "Llevar un show con un solo botón GO, lanzar toda una escena con "
                                          "sonidos enlazados, un archivo de proyecto por show con sus sonidos."),
            ("Solo lo que necesita", "Oculte en los ajustes las partes del programa que no usa."),
            ("Importa Jingle Palette", "Las paletas del Jingle Palette original se abren tal cual. "
                                       "Interfaz en ocho idiomas."),
        ],
        "screens": "Esquemas de color claro y oscuro",
        "languages": "Idiomas de la interfaz",
        "languages_text": "El programa arranca en el idioma del sistema, o en el elegido en los ajustes.",
        "free": "Libre y abierto",
        "free_text": "Open Jingle Palette es software libre bajo la licencia GNU GPL. Es una reescritura "
                     "en C++/Qt de Jingle Palette, un programa de Visual Basic 6 para Windows. El código "
                     "fuente, el seguimiento de problemas y las discusiones están en GitHub.",
        "source": "Código fuente",
        "latest": "Última versión", "released": "Publicada el {date}", "all_versions": "Todas las versiones",
        "recommended": "Para su sistema", "offline": "No se pudo cargar la lista de archivos; "
                                                      "consulte la página de versiones.",
        "mb": "MB", "beta": "beta",
        "kinds": {"windows-installer": "Instalador (.exe)", "windows-portable": "Versión portátil (.zip)",
                  "linux-appimage": "AppImage", "linux-flatpak": "Flatpak",
                  "macos-dmg": "Imagen de disco (.dmg)"},
        "not_found": "Página no encontrada", "not_found_text": "Esta página no existe. Vuelva al inicio.",
    },
    "pt": {
        "lang": "pt-BR", "locale": "pt_BR", "name": "Português (Brasil)",
        "home": "Início", "manual": "Guia de uso", "features": "Funções", "roadmap": "Roteiro",
        "build": "Compilação", "download": "Baixar",
        "menu": "Menu", "search": "Pesquisar no guia", "no_results": "Nada encontrado.",
        "on_this_page": "Nesta página", "language": "Idioma",
        "tagline": "Reprodutor de sons instantâneo para rádio, teatro e shows ao vivo",
        "description": "Reprodutor de jingles livre para Linux, Windows e macOS: jingles, fundos, efeitos e "
                       "música, cada um com um único toque. Lista de cues, sons vinculados, efeitos, MIDI.",
        "lede": "Jingles, fundos, efeitos sonoros e música, cada um com um único toque. "
                "Software livre para Linux, Windows e macOS.",
        "cta": "Baixar", "cta_os": "Baixar para {os}", "cta_guide": "Ler o guia",
        "version_line": "Versão {version}, {date}", "other_systems": "Outros sistemas e arquivos",
        "release_notes": "Notas da versão",
        "who": "Para quem é?",
        "cards": [
            ("Estúdios de rádio", "Jingles, fundos e vinhetas no ar, hora certa, mixagem automática entre "
                                  "jingles e saída para um codificador de streaming."),
            ("Teatro e shows ao vivo", "Efeitos e ambientes disparados dos bastidores, com início imediato, "
                                       "fades e loops. Uma lista de cues com um único botão GO, "
                                       "sons vinculados."),
            ("Eventos e mais", "Música de entrada, aplausos, buzinas e vinhetas para eventos, esportes, "
                               "escolas, podcasts e quizzes."),
        ],
        "highlights": "O que ele faz",
        "points": [
            ("Botões grandes", "Paletas de botões grandes que funcionam com mouse, teclado, tela "
                               "sensível ao toque ou um controlador MIDI."),
            ("Início imediato", "Quase qualquer formato de áudio, os sons continuam tocando ao trocar de "
                                "paleta, mixagem e repetição automáticas."),
            ("Efeitos ouvidos ao vivo", "Volume, equalizador, filtros, eco, reverb, compressor, distorção, "
                                        "tempo e tom, para cada botão."),
            ("Lista de cues e projetos", "Conduza um show com um único botão GO, dispare uma cena inteira "
                                         "com sons vinculados, um arquivo de projeto por show com seus sons."),
            ("Só o que você precisa", "Oculte nas configurações as partes do programa que você não usa."),
            ("Importa o Jingle Palette", "As paletas do Jingle Palette original abrem como estão. "
                                         "Interface em oito idiomas."),
        ],
        "screens": "Esquemas de cores claro e escuro",
        "languages": "Idiomas da interface",
        "languages_text": "O programa inicia no idioma do sistema, ou no escolhido nas configurações.",
        "free": "Livre e aberto",
        "free_text": "O Open Jingle Palette é software livre sob a licença GNU GPL. É uma reescrita em "
                     "C++/Qt do Jingle Palette, um programa em Visual Basic 6 para Windows. O código-fonte, "
                     "o rastreador de problemas e as discussões estão no GitHub.",
        "source": "Código-fonte",
        "latest": "Última versão", "released": "Publicada em {date}", "all_versions": "Todas as versões",
        "recommended": "Para o seu sistema", "offline": "Não foi possível carregar a lista de arquivos; "
                                                        "veja a página de versões.",
        "mb": "MB", "beta": "beta",
        "kinds": {"windows-installer": "Instalador (.exe)", "windows-portable": "Versão portátil (.zip)",
                  "linux-appimage": "AppImage", "linux-flatpak": "Flatpak",
                  "macos-dmg": "Imagem de disco (.dmg)"},
        "not_found": "Página não encontrada", "not_found_text": "Esta página não existe. Volte ao início.",
    },
    "hu": {
        "lang": "hu", "locale": "hu_HU", "name": "Magyar", "partial": True,
        "home": "Kezdőlap", "manual": "Útmutató", "features": "Funkciók", "roadmap": "Útiterv",
        "build": "Fordítás", "download": "Letöltés",
        "menu": "Menü", "search": "Keresés az útmutatóban", "no_results": "Nincs találat.",
        "on_this_page": "Ezen az oldalon", "language": "Nyelv",
        "tagline": "Azonnali hanglejátszó rádióhoz, színházhoz és élő műsorokhoz",
        "description": "Szabad jingle-lejátszó Linuxra, Windowsra és macOS-re: jingle-ök, aláfestések, "
                       "effektek és zenék, mindegyik egyetlen érintéssel indítható. Műsorlista, kapcsolt "
                       "hangok, effektek, MIDI.",
        "lede": "Jingle-ök, aláfestések, hangeffektek és zenék, mindegyik egyetlen érintéssel indítva. "
                "Szabad szoftver Linuxra, Windowsra és macOS-re.",
        "cta": "Letöltés", "cta_os": "Letöltés: {os}", "cta_guide": "Az útmutató olvasása",
        "guide_note": "Az útmutató egyelőre csak angolul érhető el.",
        "version_line": "{version} verzió, {date}", "other_systems": "Más rendszerek és fájlok",
        "release_notes": "Kiadási jegyzet",
        "who": "Kinek készült?",
        "cards": [
            ("Rádióstúdiók", "Jingle-ök, aláfestések és kísérőhangok adásban, pontos idő bemondása, "
                             "automatikus átúsztatás a jingle-ök között és kimenet streaming kódolóhoz."),
            ("Színház és élő műsorok", "Hangeffektek és hangulatok a kulisszák mögül indítva, azonnali "
                                       "indítással, ki- és beúsztatással, ismétléssel. Egyetlen GO gombbal "
                                       "vezérelt műsorlista, kapcsolt hangok."),
            ("Rendezvények és más", "Bevonuló zenék, taps, búgók és kísérőhangok rendezvényekhez, sporthoz, "
                                    "iskolákhoz, podcastokhoz és vetélkedőkhöz."),
        ],
        "highlights": "Mit tud?",
        "points": [
            ("Nagy gombok", "Nagy gombokból álló paletták, amelyek egérrel, billentyűzettel, "
                            "érintőképernyővel vagy MIDI-vezérlővel is használhatók."),
            ("Azonnali indítás", "Szinte minden hangformátum, a hangok palettaváltáskor is tovább szólnak, "
                                 "automatikus átúsztatás, ismétlés és érintéses lejátszás."),
            ("Élőben hallható effektek", "Hangerő, hangszínszabályzó, szűrők, visszhang, zengetés, "
                                         "kompresszor, torzítás, tempó és hangmagasság, gombonként."),
            ("Műsorlista és projektek", "Egy műsor vezérlése egyetlen GO gombbal, egy egész jelenet indítása "
                                        "kapcsolt hangokkal, műsoronként egy projektfájl a hangjaival együtt."),
            ("Csak amire szüksége van", "A beállításokban elrejthetők a program nem használt részei."),
            ("Átveszi a Jingle Palette-et", "Az eredeti Jingle Palette paletták változtatás nélkül "
                                            "megnyílnak. Nyolc felületi nyelv."),
        ],
        "screens": "Világos és sötét színséma",
        "languages": "Felületi nyelvek",
        "languages_text": "A program a rendszer nyelvén indul, vagy azon, amelyet a beállításokban választ.",
        "free": "Szabad és nyílt",
        "free_text": "Az Open Jingle Palette a GNU GPL alatt kiadott szabad szoftver. A Jingle Palette, egy "
                     "Windowsra írt Visual Basic 6 program C++/Qt újraírása. A forráskód, a hibakövető és a "
                     "beszélgetések a GitHubon találhatók.",
        "source": "Forráskód",
        "latest": "Legújabb verzió", "released": "Megjelent: {date}", "all_versions": "Összes verzió",
        "recommended": "Az Ön rendszeréhez", "offline": "A fájlok listáját nem sikerült betölteni; "
                                                          "nézze meg a kiadások oldalát.",
        "mb": "MB", "beta": "béta",
        "kinds": {"windows-installer": "Telepítő (.exe)", "windows-portable": "Hordozható változat (.zip)",
                  "linux-appimage": "AppImage", "linux-flatpak": "Flatpak",
                  "macos-dmg": "Lemezkép (.dmg)"},
        "download_note": "A telepítés részletei és a Windows- és macOS-figyelmeztetések angolul olvashatók:",
        "download_note_link": "Download (English)",
        "not_found": "Az oldal nem található", "not_found_text": "Ez az oldal nem létezik. Térjen vissza a kezdőlapra.",
    },
}

OS_NAMES = {"windows": "Windows", "linux": "Linux", "macos": "macOS"}

# The languages of the interface of the program, each in its own language.
UI_LANGUAGES = ("English", "Français", "Italiano", "Español", "Deutsch", "Ελληνικά", "Magyar", "Português (Brasil)")
