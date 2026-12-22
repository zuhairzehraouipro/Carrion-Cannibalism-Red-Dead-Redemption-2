# Carrion V – 5.0 beta 1

This archive contains the ASI sources, the optional bridge, offline speech production code, generated story tables and tests. The audio and LML tree are in the full playable archive.

## Rebuild on Windows x64

1. Place the full release files, including its INI, under RDR2 beside the src directory in an isolated build folder. Keep the actual game and saves outside this folder.
2. Install the Visual Studio 2022 C++ tools and Windows SDK or adjust the vcvars64.bat location in build.cmd. Python 3.11+ is needed only for pack.py and regenerating the story tables.
3. If editing the story, run python make5.py in src. The checked-in FolioLines.inl is sufficient when there are no edits. For new audio, start from empty five/v0 to five/v2 and five/en/v0 to five/en/v2 output directories in a staging copy. Run compile-lines.cmd. Invoke bin/RenderLines.exe once per voice 0, 1, 2 with the respective path to RDR2/lml/Cannibalism/dialogues/five/fr.tsv or en.tsv. The synthesizer skips existing takes. It expects six installed Windows OneCore voices listed in RenderLines.cs. The game never calls TTS services.
4. Run src/build.cmd. Set RDR2_GAME to a local folder containing ScriptHookRDRNetAPI.dll 2.2 to rebuild the C# bridge too. Otherwise the bridge from the release is reused. Tests use fake natives, and a loader stub under bin/smoke. Never deploy that stub. Place optional disposable v7 fixtures under bin/imports to exercise real migrations in the test directory. No profile ships in this source package.
5. Run python src/pack.py dist after a successful build to generate and verify the full and source archives. Development builds may use fast.cmd to run logic tests without optimizations.

FolioState.inl is a v8 append-only extension. Keep the v7 prefix of 82,768 bytes and archive version checks intact. FolioGame.hpp implements the six chapters, routes and medical logic. FolioMap.hpp owns the new pins. FolioPanel.hpp and FolioActions.inl implement the journal. VoiceTests.cpp validates the original and additional voice banks without playing through speakers.

The following older notes are retained for background. The steps above take precedence for version 5.

# Carrion 4.2.1 pour RDR2

Pour un projet bilingue, fusionnez le contenu du correctif 4.2.1 et celui de la base 4.2.0 dans la copie de travail, en conservant les fichiers les plus récents. Les dossiers de voix et de musique peuvent être régénérés localement avec les commandes ci-dessous.

Le ZIP source inclut le code, les tables et les sons de base. Les pistes de la 4.2 se trouvent dans le ZIP de jeu. Pour reconstruire le paquet à l’identique, recopiez les sous-dossiers dialogues et field du ZIP de jeu dans RDR2\lml\Cannibalism du projet avant de compiler. Vous pouvez aussi les synthétiser localement avec les commandes ci-dessous. Pour jouer, utilisez le ZIP de jeu qui contient déjà les deux binaires. Décompressez le code dans un dossier de travail distinct du répertoire d’installation.

## Compilation Windows x64

Prérequis de compilation complète

- Visual Studio 2022 avec les outils C++ x64 et le SDK Windows
- Compilateur .NET Framework 4.x 64 bits livré avec Windows
- ScriptHookRDRNetAPI.dll 2.2.0.0 pour la passerelle
- Python 3 standard pour vérifier les ressources et créer les ZIP

Dans une invite x64, réglez RDR2_GAME sur le dossier contenant l’API .NET. L’exemple ci-dessous ne suppose aucun chemin d’installation réel.

~~~cmd
set "RDR2_GAME=D:\Jeux\RDR2"
src\build.cmd
python src\verify.py
python src\pack.py dist
~~~

Sans RDR2_GAME, le script de compilation construit la partie C++ seule. Le paquet complet attend également la DLL compilée dans RDR2\scripts. La commande src\build-bridge.cmd accepte aussi en premier argument le dossier de référence de l’API .NET. Les scripts ne déploient rien dans le jeu.

Les options MSVC sont /std:c++17 /EHsc /utf-8 /permissive- /W4 /WX /O2 /MT. Hook.def décrit les six symboles C++ importés par la version testée de ScriptHookRDR2. Le fichier d’import est régénéré par lib.exe. Le chargeur et le jeu restent externes.

Les résultats se trouvent dans RDR2\Cannibalism.asi et RDR2\scripts\CarrionBridge.dll. Le répertoire bin contient les tests et la compilation intermédiaire. Garder bin hors du jeu. La DLL de bin\smoke est une doublure de test.

## Architecture

- Veilles.inl gère les conversations de rue et les récits. CaseLife.inl ajoute les demandes d’aide, les titres et les hommages. DispatchTests.hpp exerce les scénarios, les migrations et le mode de perception.
- Language.inl vérifie les tables de menus et les répliques avant le changement de langue. Le guide de la première page affecte la flèche gauche à cette commande. La valeur de [Language] Code peut être en ou fr. Le raccourci alternatif ToggleKeyVK reste facultatif. La commande python src/pack.py dist --patch produit le correctif bilingue et les sources.
- Session.hpp gère le démarrage, les missions, l’arrêt, les menus et les actions en cours.
- Chronicle.hpp et Catalog.hpp gèrent la persistance v7, les migrations par préfixe v6, v5, v4 et v3 et la réserve. Les formats précédents restent intacts.
- Continuity.inl ajoute les traits et souvenirs. Bloodlines.inl gère la diffusion. Encounters.inl charge les répliques, les sorties et les cartes. Condition.inl suit les besoins et Nightwalk.hpp les objectifs et apparitions. Acoustics.inl assure le décodage IMA et le rendu stéréo.
- Records.inl prolonge le profil par des tableaux bornés. Aftermath.inl gère les affaires, le journal, le stress, la digestion et les décisions de rêve. Stories.inl et Scenes.inl gèrent les interactions avec les habitants. Journal.inl affiche les trois nouveaux onglets.
- Runtime.hpp et Balance.hpp gèrent la simulation, les besoins, les maladies et les récompenses.
- Frontier.hpp, Society.inl et Talk.inl gèrent les contacts, les témoins, les liens de confiance, les trajets et les rendez-vous.
- Link.hpp contient une file bornée pour les appels depuis CarrionBridge.cs. Les appels au jeu restent sur le fil du script C++. Les identifiants de session invalident les anciens événements.
- Pages.hpp, Prompts.hpp et MindHud.hpp utilisent les polices et les dictionnaires chargés par le moteur.
- Perception.hpp lit les WAV et applique les effets conditionnels. Le traitement ne change ni l’appareil audio ni le volume global.

## Tests

Tests.cpp, DispatchTests.hpp, ContinuityTests.hpp, CarrionTests.hpp, SocialTests.hpp, AftermathTests.hpp et ExtraTests.hpp simulent les fonctions du moteur. VoiceTests.cpp remplace uniquement le périphérique et l’horloge pour tester la lecture réelle des fichiers PCM sans sortie sonore. Smoke.cpp charge le véritable ASI dans un environnement isolé. BridgeTests.cs exerce la lecture incrémentale, les traitements de lignes partielles et les changements de session. Les résultats et les limites sont décrits dans RDR2\lml\Cannibalism\Bilan.txt.

Pour des contrôles supplémentaires, CBA_TEST_STATE2, CBA_TEST_STATE3 et CBA_TEST_STATE4 désignent des fichiers de profil compatibles du personnage player_three, emplacement 01. Le scénario de récupération du test externe suppose le profil témoin à zéro et les valeurs de l’INI fourni. CBA_PEOPLE désigne people.json. CBA_TEST_NET est le dossier enRAGE. Le script ajoute les guillemets. CBA_TEST_XML désigne un catalogue texte compatible. Ce dernier contrôle écrit une copie de travail dans bin\test-catalog.xml. Conservez les données privées et les fichiers du jeu hors des distributions.

## Audio et ressources

Les voix de base précompilées sont incluses. Pour régénérer les lignes de base, utilisez Windows PowerShell avec les voix OneCore Paul, Julie, David et Zira disponibles, puis Python. Les commandes suivantes s’exécutent depuis la racine du projet.

~~~powershell
.\src\Speak.ps1
python src\lines.py
python src\verify.py
~~~

Speak.ps1 lit les clés Vo et Wh dans les deux tables de langue. La variable CBA_LINE limite le traitement à une clé précise. pulse.py et ambience.py régénèrent les dix bruitages. CBA_NEW=1 limite la synthèse aux 60 nouvelles lignes. La file d’événements conserve les noms d’exports CarrionFeed3 et CarrionSession3 pour permettre la lecture des événements avec le contrat initial. Aucun fichier image ou dictionnaire de texture extrait du jeu n’est nécessaire. Le paquetage vérifie la liste de fichiers, les exports, les références du pont et l’intégrité du contenu ZIP.

### Banques de la 4.2

Les tests de lecture nécessitent toutes les pistes. Ouvrez une invite de commandes Visual Studio x64 à la racine du projet. Les trois voix françaises OneCore attendues sont Paul, Julie et Hortense. Pour l’anglais, installez David, Zira et Mark (en-US). La commande de rendu ignore les prises existantes. Pour corriger une ligne, utilisez un répertoire de travail neuf ou retirez uniquement les prises concernées de la copie de travail.

~~~cmd
call src\compile-lines.cmd
for %i in (0 1 2) do bin\RenderLines.exe %i RDR2\lml\Cannibalism\dialogues\en.tsv
for %i in (0 1 2) do bin\RenderLines.exe %i RDR2\lml\Cannibalism\dialogues\fr.tsv
for %i in (0 1 2) do bin\RenderLines.exe %i RDR2\lml\Cannibalism\dialogues\lampe.tsv
for %i in (0 1 2) do bin\RenderLines.exe %i RDR2\lml\Cannibalism\dialogues\veilles.tsv
for %i in (0 1 2) do bin\RenderLines.exe %i RDR2\lml\Cannibalism\dialogues\enquete.tsv
python src\Signals.py
pushd bin
cl /nologo /std:c++17 /EHsc /utf-8 /O2 /MT ..\src\Landscape.cpp
Landscape.exe
popd
~~~

Les identifiants 0 à 2047 correspondent aux produits des huit débuts et huit fins de chaque thème de src/dialogues.txt. Les identifiants 2048 à 2111 forment le chapitre indépendant. Les prises 2112 à 2263 servent aux récits, 2264 à 2367 aux situations et 2368 à 2431 aux dossiers. Le décodeur lit les demi-octets de poids faible en premier. Les échantillons sont mono à 16 kHz avec prédicteur et index initialisés à zéro par fichier. Les lecteurs du jeu utilisent la table de référence intégrée à Acoustics.inl.

## Références techniques

- [Identifiants des textures du jeu](https://abdulkadiraktas.github.io/rdr3_discoveries/useful_info_from_rpfs/textures/menu_textures/)
- [Lecture des variations de tenue](https://noloxoyt.github.io/RRDR2/n/ped/GET_META_PED_ASSET_GUIDS.html)
- [Recherche d'une position de PNJ](https://www.rdr2mods.com/nativedb/index/pathfind/get_safe_coord_for_ped/)
- [Catégories de dommages par membre](https://noloxoyt.github.io/RRDR2/n/ped/_HAS_PED_TAKEN_GORE_DAMAGE.html)
- [Squelette humain RDR2](https://gist.github.com/masnana/4cb64b1cb5081db84415ccdfe8692345)
- [Options des animations RDR3](https://github.com/Halen84/RDR3-Native-Flags-And-Enums/blob/main/eScriptedAnimFlags/README.md)

- [Référence des fonctions natives RDR3](https://noloxoyt.github.io/RRDR2/)
- [Scénarios et animations conditionnelles](https://github.com/femga/rdr3_discoveries/blob/master/animations/scenarios/scenario_types_with_conditional_anims.lua)
- [Commandes et invites](https://redlookup.com/controls/input_context_x)
- [Structure des messages du HUD](https://gist.github.com/fingaweg/306869bc8a456088138f1318767005f7)
- [Limite de version du réglage d'honneur](https://github.com/evancogan/RDR2-Mod-Menu/blob/main/LESSONS-LEARNED.md)

Les fonctionnalités liées à la sacoche et à l'honneur sont expérimentales et désactivées par défaut. Le code d'honneur vérifie la version exacte avant de résoudre le point d'accès facultatif de ScriptHook. Aucune adresse de code du jeu n'est modifiée.
