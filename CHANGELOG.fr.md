# Journal des modifications


Ce fichier décrit les changements notables de Babet.

Le projet suit le versionnage sémantique pour ses publications. Les notes de
migration et d’utilisation sont conservées avec chaque version lorsqu’un
nouveau contrat ou une règle opérationnelle peut affecter les scripts existants.

## [Non publié]

## [2.37.0] - 2026-11-29

- Ajout de `babet.crypto` pour Argon2id, HKDF-SHA256, l’aléa et AES-256-GCM sur chaînes ou fichiers.
- SQLite3 Multiple Ciphers 2.5.1 (SQLite 3.53.4) apporte les clés binaires, la rotation et les sauvegardes chiffrées.
- Les connexions SQLite ouvertes avec une clé gardent les tables temporaires et les tris en mémoire. Une sauvegarde chiffrée hérite du chiffrement de sa source, sauf choix explicite.
- GTK accepte les mots de passe, les images en mémoire et l’effacement des sélections locales. Linux expose `babet.setDumpable`.

## [2.36.0] - 2026-11-27

- `gui.init {applicationId = "org.example.Notes"}` associe les fenêtres GTK à
  leur application sous Wayland et X11 et définit leur nom d’icône par défaut.
  La démo Notes libres fournit un lanceur et la procédure d’installation de son icône.
- `gui.init(nil)` et `gui.init({})` ont le même effet que `gui.init()`, y
  compris lorsqu’un identifiant a déjà été choisi.
- Après un échec d’ouverture de l’affichage, un nouvel appel à `gui.init()`
  renvoie l’erreur tant que GTK n’a aucun affichage par défaut.

## [2.35.0] - 2026-11-11

### Applications GUI et ressources du runtime

- `gui.selectFolder` asynchrone (GTK 4.10), annulation et callbacks protégés.
- `gui.timeout`, `gui.idle`, `gui.cancel` et `process:onExit` servis par la boucle GTK.
- Tracebacks GUI/signaux sur stderr et gestionnaire `gui.onError`.
- `window:onResize` et `requestClose` ; `close` conserve sa destruction explicite.
- `babet.runtimeInfo`, ressources binaires `babet.embedded.read/list`, `exists` et contrôle facultatif `strict`.
- Rapport ABI du runtime inclus dans les releases ; exigences de compilation portable documentées.
- Tests de comportement et d'allocation, vrai GTK et documentation FR/EN. Arité stricte conservée ; composition des retours multiples documentée.

### Compatibilité et validation

- Les erreurs des callbacks de signaux produisent désormais une traceback sur
  stderr même dans un programme sans GUI (`babet.signal callback error:`).
- Les minuteries sont à exécution unique ; les rappels en attente sont annulés
  à la sortie de boucle ou à la fermeture Lua. `onDraw` peut différer une
  modification de widget par `gui.idle`.
- Les observateurs de processus préservent le statut de sortie mémorisé. Ils
  ne vident pas les tubes de sortie et ne couvrent pas `spawnPipeline`.
- `embedded.read` est binaire et sensible à la casse ; `embedded.list` est
  trié. Ces fonctions lisent l'image exécutée, sans repli sur les fichiers du
  projet. Les workers héritent du contexte. La lecture reste limitée à 16 Mio.
- `fileExists`, l'arité stricte et la destruction explicite de `window:close()`
  restent inchangés. Utiliser `requestClose()` pour déclencher le callback
  de demande de fermeture.
- Le rapport ABI décrit les versions de symboles importées ; il ne réduit pas
  la glibc minimale et ne remplace pas les essais sur les anciennes distributions.
- La validation pré-release complète passe sur la machine du contributeur en
  normal et ASan + UBSan, avec GTK réel, workers et ressources embarquées.
- Régénération des deux manuels et correction des liens PDF vers les chapitres
  runtime et verrou de fichier.

### Nettoyage et diagnostics GUI

- Libérer le propriétaire GUI inactif sur toutes les sorties de boucle, y
  compris une erreur d'allocation Lua après disparition du dernier widget.
  Conserver ce propriétaire tant qu'un widget ou une opération en a besoin.
- Identifier correctement `gui.selectFolder` dans les erreurs de parent,
  pendant la validation des options et la préparation native.
- Réserver les quatre emplacements de pile Lua nécessaires à l'annulation des
  tâches. Contrôler les frontières d'exception des nouvelles entrées GUI,
  processus et runtime.
- Ajouter des régressions sur le transfert de la GUI entre états Lua après une
  erreur de boucle, les widgets conservés, l'annulation des tâches et les
  diagnostics de parent des sélecteurs de fichiers.

### Corrections de compilation

- Compile les bibliothèques OpenSSL avant son outil en ligne de commande,
  dans deux appels `make` successifs, pour que la compilation parallèle du CLI
  commence après la génération des en-têtes.
- Recompile Lua depuis des sources réextraites et vérifiées par SHA256 si la
  bibliothèque statique ou un en-tête public manque. La présence de
  `src/Makefile` ne masque plus l'absence du Makefile racine. Vérifie la
  bibliothèque et les quatre en-têtes publics après compilation.
- Réextrait les sources zlib, XZ, Abseil, RE2, libarchive et SQLite lorsqu'une
  reconstruction/installation est nécessaire, au lieu d'accepter un dossier
  existant. Conserve les installations complètes en cache et l'ancien arbre
  source en cas d'échec d'extraction ou de validation. Ajoute des régressions
  hors réseau sur les blocs de compilation.
- Répare les sources bzip2 incomplètes en cache avant de recompiler libbz2.
  Vérifie tous les fichiers nécessaires, réextrait l'archive contrôlée par
  SHA256 et refuse une extraction échouée avant de remplacer l'ancien arbre.
  Un échec de `make clean` n'est plus ignoré.
- Ajoute des régressions hors réseau, dont le passage par le script de build
  qui réutilisait un ancien `libbz2.a` puis échouait à copier `bzlib.h`.

## [2.34.0] - 2026-10-27

### Verrou exclusif de fichiers

- Ajout de `babet.lockFile(path)`, indépendant de GTK, avec `flock` exclusif
  sans attente : poignée ou `nil, "locked"` en cas de contention.
- `lock:write(text)` met les métadonnées à jour sur le même inode ; aucun PID
  automatique. `close()`, `<close>`, GC et fermeture de l'état Lua libèrent
  la poignée. Le fichier doit rester permanent.
- `O_CLOEXEC` et nettoyage dans l'enfant après `fork()` sans `LOCK_UN` : les
  programmes lancés ne gardent pas le verrou du parent.
- Tests de contention interprocessus, alias, workers, SIGKILL, héritage,
  allocations Lua et erreurs d'écriture intégrés à `run_tests.sh`.
- Les écritures de métadonnées ne gardent pas le verrou interne du registre ;
  des tests bloquent l’écriture et vérifient que les autres acquisitions et
  les appels à `fork()` continuent.


## [2.33.0] - 2026-10-25

### GUI — images, sélecteurs de fichiers, dépôt de fichiers et tags TextView

- Ajoute `gui.picture` pour les fichiers image : dimensions intrinsèques, modes
  d'ajustement, réduction, texte alternatif, méthodes communes et poignées de
  glisser non interactives. Un échec de chargement conserve l'image précédente.
- Ajoute `gui.openFile` / `gui.saveFile` asynchrones : dossier et nom initiaux,
  parent, filtres et sélection multiple. Un sélecteur en attente garde
  `gui.run()` actif sans fenêtre Babet. La destruction du parent, la sortie de
  boucle et la fermeture Lua annulent les demandes, sans callback tardif.
- Ajoute `label:setWrap(booléen)`, `label:setWrapMode("word"|"char"|"word-char")`
  et `label:setXAlign(0..1)` pour l’affichage des notes à hauteur dépendante de
  la largeur. Le mode de Label utilise `PangoWrapMode`, séparément du
  `GtkWrapMode` de TextView ; `setText()` conserve ces réglages.
- Ajoute `setDropTypes` pour le texte et les listes de fichiers. `onDrop` reçoit
  un sixième argument `kind` ; les chemins locaux absolus gardent leur ordre et
  les URI distantes sont filtrées. Une cible mixte reçoit une liste de fichiers
  avec `kind == "files"` et un lien sans chemin local comme texte. Les transferts
  texte et l’action MOVE par défaut restent compatibles ; les exemples d’import
  de fichiers demandent explicitement COPY.
- Ajoute les tags TextView natifs : définition du style, application et retrait,
  recherche des tags présents et de leurs segments, caractère sous un point.
  Les indices sont des octets Lua inclusifs, avec validation UTF-8 ; `setText`
  garde les définitions et retire les applications.
- Nouveaux symboles GTK optionnels : 4.6 pour les textures de fichier et le
  dépôt de fichiers, 4.8 pour l’ajustement explicite, 4.10 pour les sélecteurs.
  Les API existantes gardent leur socle GTK 4.0.
- Les données de dépôt et les ressources des tags sont protégées face aux
  callbacks, à la réentrance du GC et aux échecs d’allocation Lua/C++.
- Les erreurs des nouvelles API sont en anglais, comme le reste de Babet, et
  nomment la fonction concernée. Les échecs `nil, err` commencent par
  `babet.gui:`, par exemple `"babet.gui: requires GTK 4.10"`.

### Corrections

- Glisser depuis une autre application (problème présent en 2.32) : `onDrop` ne
  propose plus que les actions permises par la source, et `drop` reçoit l’action
  réellement transmise à la source au dernier survol, dans l’ordre de GTK
  (parent avant enfant à l’entrée, enfant avant parent pendant `motion`). Babet
  pouvait annoncer MOVE alors que GTK négociait COPY, puis rejeter un `"copy"`
  renvoyé au dépôt. Si la cible qui reçoit le dépôt n’autorise pas l’action
  négociée, `action` vaut `nil` et le dépôt est refusé.

### Tests et documentation

- Tests sur faux GTK, tests GTK réel/Xvfb et injections d’erreurs mémoire pour
  les images, sélecteurs, labels repliés, tags et dépôts, intégrés dans
  `run_tests.sh`. Un nouveau test glisse depuis un processus GTK4 séparé :
  fichiers, lien, cibles imbriquées et dépôt juste après l’entrée.
- Documentation bilingue et exemples `gui_picture` et `gui_rich_text`. Le guide
  précise que le sélecteur est toujours modal et décrit l’action reçue par une
  cible imbriquée.


## [2.32.0] - 2026-10-22

### GUI — primitives d’application de bureau GTK4

- Ajoute les volets séparés (`gui.paned`), séparateurs, images du thème, boutons
  de menu et popovers, avec menus contextuels attachés aux widgets et placés au pointeur.
- Ajoute les callbacks pointeur/clavier, masques de modificateurs, curseurs,
  infobulles, contrôle du focus, alignement, taille allouée, traduction de
  coordonnées et détection du widget sous le pointeur. Les callbacks clavier
  de fenêtre utilisent la phase de capture pour les raccourcis de l’application.
- Ajoute les modes de retour à la ligne de TextView et la modification du titre,
  de l’icône, du parent transitoire et de la modalité des fenêtres, ainsi que les
  callbacks protégés de demande de fermeture.
- Étend le glisser-déposer natif avec COPY/MOVE/LINK, aperçus personnalisés et
  callbacks begin/end/cancel. MOVE reste l’action par défaut.
- Refuse les cycles de parenté passant par les menus et popovers contextuels ;
  détache ces popovers à la destruction du parent pour permettre leur réutilisation.
- Conserve l’action négociée pendant `drop` et empêche un dépôt local Babet refusé
  de demander la suppression de la source lorsque GTK/X11 annonce un MOVE terminé.
- Libère les ressources natives lors d’une erreur d’allocation Lua dans `setDragData`.
- Réévalue l’aperçu au début du glisser et revient au widget source lorsque
  l’aperçu personnalisé n’est pas affiché, pour éviter une icône invisible.

### Tests et documentation

- Renforce les régressions des widgets, de leur durée de vie, des erreurs
  d’allocation et du vrai GTK/XTest, avec contrôle des pixels des aperçus de glisser.
- Sépare le test clavier desktop de la présentation du popover. Un test dédié
  attend son premier dessin avant de le fermer lors d’un événement ultérieur,
  pour éviter la touche perdue par GTK après `popup()` / `popdown()` immédiats.
- Ignore les journaux `babet-tests*.txt` et vérifie ces règles dans un dépôt Git
  isolé, indépendamment de la configuration personnelle et des modèles Git.
- Documente dans les deux manuels les valeurs par défaut de Paned, les touches
  consommées par les champs de texte, la géométrie après mise en page, les erreurs
  de demande de fermeture et l’enchaînement des événements des popovers.

## [2.31.0] - 2026-10-20

### GUI — drag-and-drop GTK4 natif

- Ajout de `widget:setDragData(chaine_ou_nil)` avec `GtkDragSource` et de
  `widget:onDrop(fonction_ou_nil)` avec `GtkDropTarget`, en MOVE, avec identifiants
  UTF-8 strictement validés et sans octet NUL interne.
- L’icône de glisser montre le widget-poignée au lieu de l’identifiant interne.
- Expose les callbacks protégés `enter`, `motion`, `drop` et `leave`. Prend en
  charge la désactivation/réactivation native et le nettoyage lorsque les
  callbacks ferment une fenêtre, modifient la source ou rencontrent une erreur mémoire.
- Documente la propagation entre cibles imbriquées, la revalidation du dépôt et
  le nettoyage commun des indicateurs : `leave` n’est pas garanti après un dépôt,
  et `false` ne rend pas un enfant transparent pour son parent. Éviter de combiner
  `onDrag` et le DND natif sur une poignée ; `onDrag` reste le geste des blocs libres.
- Couvre les icônes, la durée de vie des callbacks/cibles, les échecs mémoire et
  de connexion de signaux, l’imbrication et le retrait de source par des tests
  d’exécution et des tests optionnels sur le vrai GTK/XTest.

### Tests — synchronisation du premier plan du pseudo-terminal

- Attendre que le processus enfant possède le terminal au premier plan avant
  de lancer Babet dans le test de contrôle des tâches. En cas d'échec, arrêter
  proprement le lancement pour ne pas confondre un arrêt initial par `SIGTTIN`
  avec le traitement de Ctrl-Z.

## [2.30.0] - 2026-10-18

### GUI — marqueurs de jours du Calendar

- Ajout de `calendar:markDay(jour)`, `calendar:unmarkDay(jour)` et `calendar:clearMarks()` via les marqueurs natifs du calendrier GTK4.
- Ajout de `calendar:onViewChanged(fonction_ou_nil)` lors de la navigation mois/année précédent(e)/suivant(e), afin de reconstruire des marqueurs pilotés par les données sans modifier la sémantique de `onChanged()`.
- GTK4 reste chargé dynamiquement ; les symboles ajoutés appartiennent à l'API Calendar historique de GTK4.
- Teste les quatre signaux natifs de navigation Calendar avec vérification des
  dates et marqueurs, remplacement/retrait du callback, récupération après
  erreur/yield, setters réentrants et fermeture de fenêtre. Couvre chaque échec
  de connexion de signal et la libération des cycles de callbacks.
- Ajoute un scénario optionnel de navigation Ctrl+flèches avec le vrai GTK4 à la
  suite de release existante ; calcule les bilans GUI à partir des cas réussis.
- Documente la persistance des marqueurs par numéro de jour, leur rafraîchissement
  après `setDate()`, les ajustements de jour sans `onChanged` et les dates
  intermédiaires dans le callback de navigation.
- Archive la note Calendar et étend le contrôle de propreté à tous les fichiers
  `README_PATCH_*` et `LIRE_*` de la racine, liens symboliques cassés inclus.

## [2.29.0] - 2026-10-16

### GUI — récupération après un échec d’allocation

- Protège la préparation des arguments de `onDrag`, y compris l’allocation de
  la chaîne de phase, dans l’appel Lua protégé afin qu’une erreur mémoire ne
  puisse pas remonter à travers GTK.
- Libère les copies de texte GLib de TextView en cas d’échec d’allocation C++
  et restaure le thread de callback ainsi que les références natives/logiques
  du setter dans tous les chemins de sortie.
- Ajoute à `run_tests.sh` des régressions par injection d’erreurs mémoire Lua
  et C++, avec récupération après un setter en coroutine, callbacks réentrants
  et comptage des ressources libérées.

### GUI — composants GTK4 libres et correction des gestes

- `progressBar:onClick(fonction_ou_nil)` : clic principal natif `GtkGestureClick`, avec coordonnées et nombre de pressions ; barre toujours contrôlée par `setFraction()` (progression manuelle ou automatique).
- `box:reorder(enfant, precedent_ou_nil)` : réordonnancement natif `gtk_box_reorder_child_after()`, sans détacher les widgets ni perdre leur état/callbacks ; arbre Lua synchronisé et contrôles de parenté stricts.
- Tests supplémentaires avec faux GTK et Xvfb/XTest (quatre clics réels sur une barre), documentation d'utilisation avec texte barré via le CSS GTK.
- Renforcement des tests de `box:reorder()` : le faux GTK conserve et vérifie désormais l'ordre exact des enfants après chaque réordonnancement natif ; diagnostics `onClick` clarifiés et documentation complétée sur le `nil` explicite et l'accessibilité clavier.
- Ajout des composants génériques `fixed`, `textView`, `checkButton`, `progressBar` et `expander`, ainsi que `widget:setSizeRequest()` et `widget:onDrag()`. GTK4 reste optionnel, chargé à la demande et non lié directement.
- `onDrag` mesure désormais les déplacements depuis le début dans le repère stable de la surface GTK, même si le titre ou la poignée se déplace. Les contrôles interactifs conservent leurs gestes natifs et refusent `onDrag`.
- Refus des cycles parent/enfant dans `add()` et `fixed:put()` avant modification des propriétés GTK/Lua. Correction du diagnostic d'un deuxième enfant ajouté à un expander.
- Un `expander` replié ne contourne plus ces contrôles : GTK laisse alors son enfant sans parent, donc Babet lui donne une boîte interne permanente et détecte les cycles sur son propre arbre logique. Les cycles et les doubles parents qui passent par un expander replié sont refusés au lieu de provoquer une boucle infinie ou un `Gtk-CRITICAL` au dépliage.
- Démonstration de notes libres, tests déterministes avec faux GTK (repère local mouvant) et test optionnel Xvfb/XTest de glisser-déposer sur une véritable poignée mobile.

### Processus — nettoyage des pipelines terminés

- Les pipelines dont les étapes ont déjà été récupérées ferment immédiatement leurs descripteurs dans `close`, `__close` et `__gc`, sans pause systématique de 500 ms. Le délai de grâce et la récupération forcée restent en place pour les processus encore actifs.
- Ajout d'une régression chronométrée sur les pipelines terminés.

## [2.28.1] - 2026-10-10

### GUI — alignement avec le vrai GTK4

- `Entry:setText()` masque désormais les notifications GTK intermédiaires (suppression puis insertion) et garantit un contrat Babet déterministe : un seul `onChanged` avec la valeur finale si le texte change, aucun callback si la valeur finale est identique.
- Le faux runtime GTK reproduit le comportement observé avec GTK 4.14 afin que les tests valident réellement cette coalescence au lieu de figer un comportement artificiel.
- `DrawingArea:onClick()` transmet maintenant un quatrième argument, `n_press`, correspondant au nombre de pressions consécutives fourni par `GtkGestureClick`; les callbacks Lua à trois paramètres restent compatibles.
- Le CSS préfère `gtk_css_provider_load_from_string()` lorsqu'il est disponible (GTK >= 4.12) et conserve `gtk_css_provider_load_from_data()` comme repli pour GTK 4.0 à 4.10.
- Ajout d'une régression optionnelle contre le GTK4 système sous Xvfb, avec `G_DEBUG=fatal-criticals`, incluant un vrai dessin Cairo et un double-clic injecté par XTest pour vérifier `n_press` ; elle est ignorée proprement si GTK4/Xvfb/X11/XTest n'est pas disponible.
- Le test GTK réel attend explicitement le premier `onDraw` avant d'injecter les clics, ce qui supprime la course entre apparition de la fenêtre X11 et disponibilité réelle de la boucle GTK ; en cas de timeout, stdout/stderr sont conservés dans le diagnostic.
- Nettoyage de la documentation GUI : suppression des mentions « non publié », correction de la version d'introduction de `DrawingArea:onClick` (2.27.0) et archivage des anciennes notes de chantier hors de la racine du dépôt.

## [2.28.0] - 2026-10-07

### GUI — personnalisation native GTK4

- Ajout de `babet.gui.setCss(css_or_nil)` pour installer, remplacer ou retirer une feuille de style GTK au niveau de l'application.
- Ajout de `widget:addClass(name)` et `widget:removeClass(name)` pour appliquer des classes CSS aux widgets.
- Le style est disponible sur tous les widgets GUI vivants sans exposer une introspection GObject générique.
- Le support repose sur `GtkCssProvider` et la priorité CSS application de GTK4.
- GTK reste optionnel, chargé dynamiquement et absent des dépendances directes de Babet à l'édition de liens.
- La durée de vie du provider CSS et son nettoyage avec le propriétaire GUI sont gérés par Babet.
- Ajout de tests structurels, d'exécution et de faux runtime GTK couvrant le chargement CSS et les classes des widgets.

## [2.27.0] - 2026-10-07

### GUI — DrawingArea cliquable

- Ajout de `DrawingArea:onClick(function(x, y, button) ... end)`.
- Le callback reçoit les coordonnées logiques dans le widget ainsi que le numéro du bouton de la souris.
- `onClick(nil)` retire le callback ; son remplacement et son auto-retrait sont pris en charge.
- Un callback de clic peut modifier les widgets et demander un redessin avec `queueDraw()`.
- La gestion du pointeur GTK4 repose sur `GtkGestureClick`, chargé via le loader GTK dynamique et paresseux de Babet.
- Babet conserve l'absence de dépendance GTK/GObject/GLib directe à l'édition de liens.
- Ajout de tests de régression couvrant les coordonnées, le bouton de souris, la durée de vie du callback, son auto-retrait, le redessin et l'absence de symboles GTK.

## [2.26.0] - 2026-10-07

### GUI — conteneurs et saisies restantes (lots 3 à 6, après la 2.25.0)

- ajoute `Box:remove(enfant)` et `Box:clear()` en préservant la validité des
  handles retirés, afin de pouvoir reconstruire un historique sans recréer la
  fenêtre ;
- ajoute `gui.scrolledWindow()`, conteneur défilant à un enfant, avec les mêmes
  opérations `remove` et `clear` ;
- ajoute `gui.spinButton({min=?, max=?, step=?, value=?, digits=?})`, `getValue`,
  `setValue` et `onChanged`, avec validation stricte des nombres finis et
  protection des callbacks synchrones ;
- ajoute `gui.calendar({year=?, month=?, day=?})`, `getDate`, `setDate` et
  `onChanged`, avec validation grégorienne et prise en charge des dates passées ;
- ajoute à tous les widgets `setMargins`, `setHExpand`, `setVExpand`,
  `setVisible` et `setSensitive` ;
- étend le chargeur GTK dynamique sans ajouter d'en-têtes GTK ni de liaison
  directe, et conserve une API Calendar compatible avec les GTK 4 antérieurs à
  4.20 ;
- ajoute une régression dédiée aux conteneurs, callbacks synchrones, cycles GC,
  erreurs de connexion de signal, validation des arguments et propriétés
  communes, intégrée à `run_tests.sh`, ainsi que la documentation FR/EN et les manuels PDF régénérés.

### Dessin GUI (lot 2, après la 2.25.0)

- corrige le nettoyage des caches de polices du test Cairo réel : destruction
  du contexte et de la surface, remise à zéro des caches Cairo, puis finalisation
  de Fontconfig ; teste les redessins de texte après réinitialisation. Conserve
  la détection des fuites et le code GUI de production, et garde les diagnostics
  d'erreur complets des sous-processus ;
- ajoute `gui.drawingArea({width=?, height=?})`, `onDraw(fn_ou_nil)` et
  `queueDraw()`, avec un contexte Cairo minimal pour lignes, formes et texte ;
- invalide le contexte emprunté après chaque callback, même en cas d'erreur ;
  protège aussi la création des arguments Lua à la frontière native GTK ;
- refuse les mutations de widgets pendant le dessin et diffère leur collecte
  jusqu'au retour de GTK ; conserve le chargement optionnel, sans en-têtes de
  développement GTK/Cairo ni liaison directe ;
- ajoute les tests runtime, packaging, erreurs d'allocation et pixels Cairo
  réels si disponibles, un exemple de courbe et les guides/PDF français/anglais ;
- prépare la suite du lot 2 ; les lots 3 à 6 ci-dessus complètent désormais
  retrait/vidage, ScrolledWindow, SpinButton, Calendar et mise en page commune.

## [2.25.0] - 2026-10-06

### GUI Entry (premier lot de widgets de saisie)

- ajoute `babet.gui.entry({text=?, placeholder=?, editable=?})`, `getText`,
  `setText`, `setPlaceholder`, `setEditable`, `onChanged` et `onActivate` ;
- conserve GTK 4 optionnel, son chargement à la demande et les opérations sur
  le thread principal, sans paquet de développement GTK ni liaison directe ;
- protège les callbacks synchrones de changement de texte lorsqu'ils ferment
  une fenêtre ou rappellent un setter ; ils peuvent être remplacés ou retirés
  avec `nil` explicite ;
- permet la collecte des cycles widget/callback qui capturent leur propre
  widget, y compris pour les boutons existants, tout en conservant les enfants
  d'un parent vivant ;
- ajoute les régressions Entry à `run_tests.sh`, la documentation FR/EN et
  `examples/gui_entry`. SpinButton, Calendar et le dessin restent à venir.

### Documentation, déploiement et validation

- inclut le chapitre GUI dans les deux manuels PDF et aligne CMake, les README
  et les index des manuels sur `2.25.0` ;
- les applications GUI produites par `--create-exe` restent mono-fichier et
  exigent GTK 4 sur la cible. Le déploiement sans GUI est inchangé.
  Reconstruire les applications générées pour intégrer la nouvelle API et les
  correctifs de durée de vie ;
- l'implémentation Entry a passé la campagne complète `--release` du
  mainteneur : ASan/UBSan, build normal, régressions runtime/packaging et tests
  réseau. Le mainteneur indique également que l'exemple graphique semble
  fonctionner.

## [2.24.2] - 2026-10-05

### Cohérence de la version publiée

- aligne à `2.24.2` la version CMake, les README, les index des manuels et
  les PDF régénérés, après l'incohérence de version signalée pour le tag
  publié `v2.24.1` ;
- conserve ce tag publié ainsi que les correctifs et notes de compatibilité
  détaillés sous 2.24.1. Cette version ne change aucune implémentation du runtime.

## [2.24.1] - 2026-10-05

### Correctifs de l'audit et notes de compatibilité

- regroupe les corrections détaillées ci-dessous : préservation des fichiers,
  réseau et processus, durée de vie des ressources Lua, identité de l'image
  exécutable et déploiement atomique ;
- **Compatibilité SQLite** : en cas de succès, `db:query` renvoie
  `stmt, nil, nil, stmt`. Pour passer uniquement son itérateur à une autre
  fonction, utiliser une variable locale ou des parenthèses, par exemple
  `table.insert(t, (db:query(sql)))`. Conserver les quatre valeurs dans un
  `for` générique ;
- reconstruire les applications générées avec ce runtime pour y intégrer les
  correctifs. Utiliser `--create-exe` : l'ajout manuel d'un ZIP n'est plus pris
  en charge. Appliquer `strip` au runtime nu avant le packaging et ne pas
  compresser ce runtime avec UPX ;
- précise que le déploiement atomique remplace un lien symbolique à
  `/usr/local/bin/babet` sans modifier le fichier vers lequel il pointait.

### Audit du 25 septembre 2026 — lot 17c : nom du fichier exécuté dans le test

- conserve aussi le nom `sleep` sur disque pour la copie utilisée dans le
  scénario `running-inode`, afin de couvrir une sélection de l'utilitaire par
  le chemin exécuté. Le lot 17b ne préservait que `argv[0]` ;
- adapte les contrôles du temporaire à cette destination privée de test et
  conserve les vérifications d'installation atomique et les 17 contrôles ;
- affiche `deployment preflight lot17c` au démarrage pour identifier la révision
  effectivement exécutée. Aucun changement du runtime ou du déploiement réel.

### Audit du 25 septembre 2026 — lot 17b : portabilité du test de déploiement

- conserve `sleep` comme nom de commande lors du lancement de sa copie nommée
  `babet` dans le test d'installation sur un exécutable actif. Les coreutils
  multicommandes peuvent ainsi sélectionner la bonne fonction ; le test
  continue d'exécuter l'inode copié qui sera remplacé pendant l'installation ;
- conserve les 17 contrôles et les vérifications de survie du processus,
  d'identité et de contenu de l'ancien fichier. Aucun changement du runtime
  ou du script de déploiement.

### Audit du 25 septembre 2026 — lot 17 : installation atomique

- crée l'application de vérification dans `build/deploy-smoke.*`, sans dépendre
  d'un `$TMPDIR` autorisant l'exécution ;
- prépare le runtime avec les permissions `0755` dans un fichier temporaire
  du dossier cible, puis le publie par renommage atomique. Une copie échouée
  ou interrompue conserve l'installation précédente ; les processus déjà
  lancés gardent leur ancien inode. Le temporaire est nettoyé sur sortie
  normale, erreur et signaux HUP/INT/TERM ;
- étend le préflight à 16 scénarios de déploiement et un contrôle des règles
  Python du `.gitignore`. Le correctif livre à nouveau ce fichier caché,
  déjà présent dans le ZIP du lot 16, pour éviter une extraction incomplète.

### Audit du 25 septembre 2026 — lot 16 : déploiement et UPX

- retire la compression UPX automatique de `build_and_deploy.sh`, incompatible
  avec le descripteur d'image du lot 15 ; vérifie la création et l'exécution
  d'une petite application avant de remplacer le binaire installé ;
- précise le diagnostic d'un descripteur absent : runtime possiblement compressé
  ou réécrit (UPX), à reconstruire et utiliser sans compression ;
- ajoute huit scénarios isolés du script de déploiement et un test réel UPX
  optionnel dans le build normal. L'absence d'UPX, un format non accepté par
  l'outil ou le build instrumenté sont signalés explicitement comme SKIP ;
- ignore `__pycache__/` et `*.py[cod]` dans Git. Ces règles n'effacent pas les
  caches existants et ne filtrent pas automatiquement les ZIP créés à la main.

### Audit du 25 septembre 2026 — lot 15 : identité des applications et suppression EXDEV

- distingue le runtime nu d'une application par un descripteur dans l'image
  chargée, renseigné par le builder avant publication atomique ; les signatures
  ZIP accidentelles ne bloquent plus le runtime nu ;
- contrôle les bornes de l'archive, sa fin et `main.lua` pour une application
  marquée : une troncature, des données ajoutées ou une archive invalide ne
  permettent plus de retomber dans la CLI ou le builder ; conserve les erreurs
  explicites d'ouverture et de lecture de l'image ;
- refuse les descripteurs absents, ambigus ou invalides pendant la génération,
  sans remplacer une sortie existante ; conserve le packaging sans toolchain
  externe et le fonctionnement après copie, renommage ou strip du runtime nu ;
- **format des exécutables** : reconstruire les applications existantes avec
  ce runtime pour obtenir ces protections. Une concaténation manuelle runtime
  + ZIP ne produit plus une application reconnue. Faire le strip du runtime
  avant le packaging, pas de l'application générée ;
- garde l'inode copié ouvert jusqu'à la suppression EXDEV de `moveTree` et
  compare son identité à celle du chemin source avant `unlink`. Un remplacement
  détecté est conservé et signalé ; `lstat` puis `unlink` ne sont pas atomiques ;
- ajoute 22 scénarios d'identité d'image et 5 scénarios de suppression EXDEV ;
  adapte les archives malformées de test au nouveau format et l'injection de
  lecture aux appels stdio renforcés. Le hook de signaux déjà activé conserve
  le comportement documenté du lot 14.

### Audit du 25 septembre 2026 — lot 14 : régressions confirmées par la seconde revue

- retire l'activation automatique du hook d'instructions au démarrage : un
  `signal.handle(name, fn)` ou `curses.start()` réussi l'active à la demande ;
  conserve la restauration des hooks du thread principal et de l'appelant,
  ainsi que leur héritage par les coroutines créées ensuite. Les coroutines
  créées auparavant doivent être prises en compte explicitement, comme décrit
  dans les guides signaux/curses ; le hook déjà activé n'est pas désinstallé ;
- distingue une absence de ZIP des échecs d'ouverture, de lecture et des autres
  erreurs d'initialisation du lecteur : une image exécutable inaccessible ne
  permet plus de basculer une application générée en CLI ou builder ;
- fait sortir `curses.readKey` avec `nil, "interrupted"` si un callback arrête
  curses, avant tout nouvel accès à l'écran, aux deux points de dispatch ;
- vérifie les sources de copie avec `O_PATH` et ouvre ensuite uniquement
  l'inode régulier vérifié via procfs, avec `O_NOCTTY`. Les périphériques ne
  sont plus ouverts en lecture avant leur refus dans le fallback EXDEV ;
- **compatibilité SQLite (changement du lot 5)** : `db:query` renvoie désormais
  quatre valeurs en succès au lieu d'une (`stmt, nil, nil, stmt`). Les appels
  qui propagent tous les résultats, tels que `table.insert(t, db:query(sql))`,
  doivent être adaptés : `table.insert(t, (db:query(sql)))` ou variable locale
  pour ne garder que l'itérateur. Le `for` générique doit conserver les quatre
  valeurs pour bénéficier de la fermeture déterministe ; les échecs restent
  `(nil, err)` et `prepared:query` est inchangé ;
- ajoute des tests du démarrage et des hooks dans les trois modes, des erreurs
  de lecture injectées, des courses déterministes curses sous PTY et des
  sources de copie remplacées, plus un vrai périphérique PTY privé.

### Audit du 25 septembre 2026 — lot 13 : bilan et précision du guide

- corrige le guide de démarrage : les modules Lua empaquetés sont lus dans
  le ZIP, mais les chargeurs disque et `package.loadlib` restent disponibles ;
  distingue ces modules natifs Lua des plugins Babet et précise le besoin GTK4
  des applications GUI ; aucun comportement du runtime n'est modifié ;
- ajoute `AUDIT_2026-09-28.fr.md`, bilan des corrections, de la validation
  pré-release du lot 12 et des contrats conservés, pour la prochaine revue.

### Audit du 25 septembre 2026 — lot 12 : état partagé et chargement GTK

- étend la protection de `setenv`, `chdir` et des mutations `os.setlocale`
  à la première tentative de chargement GTK, y compris `gui.available()` ;
  le verrouillage précède `dlopen` et reste permanent même après un échec ;
- partage le même verrou avec les workers et les consultations de locale,
  sans le garder pendant les constructeurs natifs ou les appels GTK ;
- documente la configuration à effectuer avant workers/GUI et la responsabilité
  des hôtes et plugins pour leurs propres threads et appels directs à la libc ;
- ajoute des régressions avec un vrai thread natif démarré par une bibliothèque
  GTK de test, des échecs de chargement/initialisation, des coroutines et workers,
  ainsi qu'un test de sérialisation des mutations avec le verrouillage.

### Audit du 25 septembre 2026 — lot 11 : contrats des autorités TLS

- corrige la documentation HTTP : un `ca_cert` non vide remplace les autorités
  par défaut de la requête, y compris pour `download` ; TLS socket, STARTTLS et
  WebSocket ajoutent les CA personnalisées aux autorités déjà chargées ;
- précise le cas des chaînes vides, l'isolation par appel, la vérification de
  l'identité et la différence avec le pinning de certificat ou de clé ;
- ajoute des régressions locales avec deux CA distinctes et plusieurs
  certificats, en modes fichier, dossier et embarqué, dans l'état principal
  et des workers simultanés. Les politiques de confiance du runtime sont
  conservées ; seule leur documentation et leur couverture de tests changent.

### Audit du 25 septembre 2026 — lot 10 : commandes standard des workers

- lance `os.execute` et `io.popen` des workers avec un masque de signaux vide
  dans l'enfant, y compris lorsque le shell conserve le masque hérité ;
- évite que `os.execute` d'un worker ignore temporairement `SIGINT` et
  `SIGQUIT` dans tout le processus ; conserve les dispositions du parent ;
- conserve les résultats et fichiers Lua, attend l'enfant à la fermeture et
  ferme les ressources sur les échecs natifs ou d'allocation ; empêche les
  lancements suivants d'hériter des extrémités de pipe conservées par le parent ;
- ajoute des tests natifs avec erreurs injectées et des tests de vrais workers
  en modes fichier, dossier et embarqué aux validations normale et instrumentée.
  Les appels restent bloquants ; les fonctions de l'état principal sont inchangées.

### Audit du 25 septembre 2026 — lot 9 : sortie contrôlée du programme

- restaure curses lors de `os.exit`, avec ou sans fermeture Lua, en modes
  fichier, dossier et exécutable généré ; neutralise les callbacks GUI ;
- conserve les règles Lua des arguments et codes de sortie, le vidage des
  buffers de fichiers et les finaliseurs demandés par `close` ; évite une
  seconde fermeture de la VM si un finaliseur appelle lui-même `os.exit` ;
- remplace la terminaison native après `os.exit` par `_Exit` : pas de callbacks
  `atexit` ni de destructeurs statiques concurrents avec les threads encore
  actifs. Le retour normal conserve le nettoyage natif habituel. Ce changement
  de contrat est détaillé dans `docs/fr/runtime-exit.md` ;
- ajoute des régressions PTY, coroutines, finaliseurs, sorties avec workers
  actifs et plugin natif. L'embedding et le refus de sortie des workers
  conservent leur politique existante.

### Audit du 25 septembre 2026 — lot 8 : performances de fusion des tables

- remplace les parcours quadratiques de `mergeTables` par une copie directe
  des listes denses et un tri borné en O(k log k) des clés positives creuses ;
- conserve l'ordre par source, le compactage, les écrasements de clés-map,
  les références partagées et l'accès brut ; préserve les clés 64 bits sur ARM32 ;
- confie le stockage temporaire à Lua, borne les écritures même si un finaliseur
  modifie la source et protège l'incrément de l'indice du résultat ;
- ajoute aux validations normale et instrumentée des tests de contrat,
  de comparaison à une référence, de nombre de parcours et d'erreurs mémoire.

### Audit du 25 septembre 2026 — lot 7 : chargement embarqué et manque de mémoire

- protège la construction des résultats du searcher embarqué : une allocation
  Lua échouée libère les chemins, diagnostics et buffers C++ avant de remonter ;
- convertit les exceptions natives en erreurs Lua après nettoyage C++, sans
  arrêter le processus ni charger un module disque après un échec natif ;
- ferme l'archive embarquée sur chaque sortie C++, même si la construction du
  diagnostic manque de mémoire lors du traitement d'une première erreur ;
- ajoute aux validations pré-release des échecs d'allocation Lua/C++ avec
  comptage des buffers et descripteurs, de vrais ZIP et des tests de require.

### Audit du 25 septembre 2026 — lot 6 : sortie des workers et locale partagée

- fait lever une erreur Lua à `os.exit` dans les workers au lieu d'arrêter le
  processus, y compris via les coroutines, les alias et les workers imbriqués ;
- interdit les mutations Lua `os.setlocale` après la première tentative de
  spawn validée, sous le verrou existant de l'état processus ; conserve les
  consultations, copie leurs résultats sous verrou et maintient la restriction
  après recréation d'un contexte d'intégration ;
- conserve `os.exit` standard dans l'état principal et la configuration de la
  locale avant le premier spawn ; documente `return` pour terminer un worker ;
- ajoute 60 vérifications en modes dossier/embarqué et deux tests d'intégration
  aux validations pré-release normale et instrumentée.

### Audit du 25 septembre 2026 — lot 5 : durée de vie du runtime et des curseurs

- installe les hooks d’instructions signaux/terminal par thread Lua au démarrage,
  permet leur héritage par les coroutines et restaure les hooks réels du thread
  principal et de l’appelant lors d’un handle, sans marqueur global périmé ;
- finalise les curseurs SQLite temporaires dès la sortie du for générique ou
  d’une portée `<close>`, y compris sur erreur ou fermeture de coroutine ;
  conserve close explicite, les échecs `(nil, err)` et les statements réutilisables ;
- réserve le créneau du contexte d’embedding jusqu’à la fin de sa destruction,
  sans garder le mutex pendant les finaliseurs Lua : un create réentrant ou
  concurrent renvoie BUSY sans interblocage ;
- ajoute 16 régressions SQLite en modes dossier et généré et 12 régressions
  signaux/cycle de vie via l’hôte C aux validations normale et instrumentée.

### Audit du 25 septembre 2026 — lot 4 : cohérence des exécutables générés

- lit l’inode exécuté via `/proc/self/exe`, y compris les modules des workers
  existants/nouveaux et la copie du runtime par le builder, malgré un
  remplacement atomique ou une suppression du chemin de l’exécutable ;
- aligne les loaders embarqués sur le chargement Lua depuis un fichier pour
  le BOM UTF-8, les lignes initiales `#`, les numéros de ligne et le bytecode ;
- refuse les fichiers Lua dépassant 16 Mio avant publication, vérifie aussi
  le ZIP terminé en cas de croissance d’une source et préserve l’ancienne sortie ;
- conserve les limites du loader pour les ZIP externes/anciens et ajoute des
  régressions comportementales aux validations normale et instrumentée.

### Audit du 25 septembre 2026 — lot 3 : état des flux réseau

- ferme un socket TLS après l'abandon d'un `send` ayant tenté `SSL_write`,
  même si aucun octet applicatif n'a encore été annoncé comme envoyé ;
- ferme les WebSocket dont une émission a été abandonnée, y compris entre
  fragments ou pendant Ping/Pong, avant de dispatcher un callback de signal ;
- préserve les connexions après les erreurs de validation avant émission et
  les sockets TLS après un timeout précédant toute tentative `SSL_write` ;
- découpe les lignes déjà conservées par `recv_all` avant toute attente réseau,
  conserve la suite et applique la limite de 8 Mio aux données tamponnées ;
- ajoute 32 régressions TCP/TLS/WS/WSS à la validation normale et instrumentée.

### Audit du 25 septembre 2026 — lot 2 : signaux réseau et processus

- protège les appels TLS de socket, WebSocket et HTTP contre les arrêts par
  `SIGPIPE`, y compris pendant connexion, lecture et fermeture ; le masque
  du thread est restauré, la disposition du signal et les signaux déjà en
  attente sont conservés ;
- remet le masque des signaux à vide dans les enfants de `exec`, `spawn`,
  `pipeline` et `spawnPipeline` avant `execve`, y compris depuis un worker,
  pour que les programmes externes puissent recevoir notamment `SIGTERM` ;
- ajoute des tests comportementaux de masque, de terminaison par signal et
  d'erreur d'écriture TLS, exécutés dans les deux builds de `--release`.

### Audit du 25 septembre 2026 — lot 1 : préservation des fichiers

- refuse les racines symboliques avec suffixe `/` ou `/.` dans `rmdir` et
  `rmdirAll`, sans parcourir ni supprimer leur cible ;
- refuse `copyTree` et `moveTree` vers un ancêtre de la source avant toute
  modification, en complément du refus des descendants et de la source ;
- remplace le balayage récursif final de `moveTree` par la suppression des
  seuls liens scannés et des dossiers vides, avec revérification des identités :
  les nouvelles entrées non transférées sont conservées et signalées ;
- empêche le fallback de copie inter-filesystems de bloquer sur une FIFO ;
- ajoute des tests fonctionnels dans les auto-tests dossier/embarqué et des
  injections déterministes après scan, exécutées par `run_tests.sh`.

## [2.24.0] - 2026-09-02

### Release / architecture — suite

- rend la couverture sanitizer de pré-release explicite par architecture après le diagnostic du builder ARMv6 natif : `--sanitizers` conserve son sens historique ASan+UBSan, un nouveau mode explicite `--ubsan` utilise un arbre séparé `project_build_ubsan`, et `--release` sélectionne UBSan seul pour `linux-armhf` tandis que x86_64/AArch64 gardent ASan+UBSan. Des programmes minimaux indépendants de Babet montrent que l’ASan GCC 12 du builder ARMv6 échoue avant `main()` (puis segfault avec les contournements preload/statique), alors que `libatomic` direct et UBSan passent ; le rapport ARMHF enregistre donc `pre_release_sanitizers=UBSAN_ONLY` au lieu de fabriquer un faux PASS ASan. Le runner natif ajoute aussi `--suspend-watchdog` en opt-in : il enregistre de façon persistante les feeders `watchdog.service`/`wd_keepalive.service` initialement actifs avant `stop`, lance un gardien de restauration privilégié détaché tant que l’autorisation sudo est disponible, attend son handshake explicite `ready` plutôt que le PID transitoire du lanceur `sudo`/`setsid`, vérifie le désarmement matériel lorsqu’il est visible et laisse ce gardien restaurer après une sortie normale ou la disparition du parent, y compris `SIGKILL`, sans dépendre d’un timestamp sudo encore valide plusieurs heures plus tard ; le marqueur reste le secours après coupure/reboot/échec du gardien, les unités ne sont jamais `disable`/`mask`, et une machine sans watchdog reste un no-op.
- ajoute `tools/run_native_arch_release_validation.sh` comme porte de validation native de release pour x86_64, aarch64 et armhf : le runner exige un hôte natif, exécute toute la campagne pré-release, vérifie le contrat GC/OpenSSL adopté et la matrice TLS déterministe sur le build final, empaquette exactement ce binaire normal validé sans le reconstruire, contrôle l’architecture ELF (dont l’ABI hard-float armhf), valide les checksums release/SDK et exécute les sept exemples depuis le SDK empaqueté. Le runner conserve un journal stable `native-arch-validation.log`, prend en charge `--resume-packaged` avec preuve liée au binaire courant, évite l’ancien piège `ar t | awk ... exit` sous `pipefail`/SIGPIPE et intègre l’armement déterministe de Ctrl-Z requis par la campagne ARM native. La matrice finale issue d’un arbre source identique est verte sur les trois architectures : `linux-x86_64` à 13 842 952 octets strippés avec ASan+UBSan, `linux-aarch64` à 12 487 256 octets avec ASan+UBSan et `linux-armhf` à 9 861 000 octets avec UBSan seul. Les trois passent le contrat de production GC/OpenSSL, la matrice TLS 7/0/0 et les exemples SDK 7/7. Les SHA-256 finaux des tarballs SDK sont `023bcdeaf4f53ac319e1b434db2eab03fedf380ca2231cc2dc9e1e8f7dcc023b` pour x86_64, `75224706619a6facb5ac9f6106e7b1dbf2e3b674adc70d1dc06013a2aceb2f5d` pour aarch64 et `9393559d2debf0e89ec5ca0410a9ef57b7a59a6700679e67a0163af7a5d08515` pour armhf.
- corrige le saut intermittent des tests TLS positifs sur ARMHF à leur source canonique. `build_local.sh` recrée `test/` depuis `examples/`, donc `examples/selftest/suites/network/tls.lua` est la référence ; le certificat autosigné local de test utilise désormais EC P-256 au lieu d’une génération RSA-2048 coûteuse, avec un timeout de 60 secondes conservé uniquement comme garde-fou contre un blocage. Cinq exécutions embarquées ARMHF consécutives conservent les 3792 tests communs, puis les validations natives finales x86_64, aarch64 et armhf terminent toutes la matrice TLS à 7 PASS / 0 FAIL / 0 SKIP.
- empaqueter le SDK développeur statique autonome comme artefact de release officiel, versionné et propre à l'architecture (`linux-x86_64`, `linux-aarch64`, `linux-armhf`), avec son propre checksum SHA256 ;
- inclure `LICENSE` et `THIRD_PARTY_NOTICES.md` dans le SDK redistribuable, valider l'archive statique aplatie avant empaquetage et tester le nommage/packaging sans exiger une machine ARM ;
- ajouter les vues d'ensemble bilingues `ARCHITECTURE.md` / `ARCHITECTURE.fr.md`, qui distinguent le cœur mono-fichier `--create-exe`, les plugins natifs du CLI, l'embedding `libbabet` et l'exception GUI GTK système assumée.
- renommer le paquet développeur désormais général de `build/embedding-sdk` / `*-embedding-sdk.tar.gz` vers `build/sdk` / `*-sdk.tar.gz`, sans réécrire les entrées historiques 2.23.0, et inclure la vue d'ensemble d'architecture dans le SDK ;
- démarrer l'étude des profils façon Gentoo avec un `build_local.sh --size-audit` optionnel produisant une attribution par map du linker ; différer explicitement les switches/profils jusqu'aux builds différentiels mesurant une fonctionnalité retirée à la fois.

- durcit l'analyseur `--size-audit` après que le premier essai x86_64 réel a révélé un cas lié à la locale de binutils : l'analyse ne dépend plus du titre anglais de la map GNU ld, la fixture couvre un titre localisé et des lignes repliées, et les erreurs du parseur conservent désormais leur diagnostic.
- étend l’étude différentielle x86_64 avec les gains réels mesurés par composant (réseau 13,84 %, archive/compression 11,68 %, SQLite 8,43 %, find+RE2 5,40 %) et deux expériences mainteneur combinées : réseau+hash OpenSSL, puis les quatre gros blocs ensemble ; aucun profil de build supporté n’est encore introduit.
- clôt Candidate 8 avec huit mesures réelles de taille strippée : le hashing seul économise 32 768 octets, réseau+hashing révèle un effet OpenSSL partagé de 5 544 064 octets et quatre-gros+hashing descend à 3 830 560 octets ; malgré cette amplitude pour les builds personnalisés, les éditions publiques `minimal`/`standard`/`full` sont refusées car `--create-exe` hérite du runtime builder et la matrice permanente capacités/tests/distribution n'est pas justifiée.
- met à jour la baseline de sécurité OpenSSL vendored de 3.5.6 vers 3.5.8 (SHA-256 source `a8f84a39918ec6415ce765d9b429d313ba97b8143169c172e734b9514464f5b2`) et rend le cache de build strictement lié à la version afin qu'un ancien `libssl.a` ne satisfasse pas une nouvelle version épinglée.
- démarre Candidate 9 en observation/protection uniquement : analyse de la map GNU ld exacte de `--size-audit` sans relink, attribution de `libcrypto.a`/`libssl.a` par membre d'archive, renforcement TLS déterministe (vraie chaîne intermédiaire, protocoles/chiffrements/groupes/signatures forcés, dont le groupe hybride PQ OpenSSL 3.5 lorsqu'il est disponible) et audit du probing trust-store existant. Aucune option OpenSSL `Configure no-*` n'est ajoutée.
- clôt Candidate 9 par un STOP sur la réduction de capacités OpenSSL : le plafond sûr reste sous le seuil préfixé de 512 KiB ; conserve OpenSSL 3.5.8 et la matrice TLS déterministe renforcée à 7/0/0, puis démarre Candidate 10 comme mesure A/B/C du GC de sections avec un seuil réel de 256 KiB et une régression exacte de la surface runtime `babet.*`.
- Candidate 10 mesure un gain réel de 1 118 208 octets (7,18 %) avec le seul `--gc-sections` du linker ; le découpage fonctions/données du code Babet est refusé car son gain marginal n'est que de 61 440 octets.
- Candidate 11 isole l'effet du découpage OpenSSL avec un témoin reconstruit selon la configuration de production, puis impose une vraie locale UTF-8 non-C, un audit des sections éliminées, un benchmark TLS local à médianes et la campagne normale/sanitizers/release complète sur A et D. Le build ordinaire reste inchangé.

### Direction GUI optionnelle post-2.23

- retire du projet actif le prototype compagnon FLTK et ses préflights après son expérience `libbabet` / fonctions hôte ;
- ajoute `babet.gui` avec GTK 4 chargé paresseusement depuis `libgtk-4.so.1` via un pont étroit `dlopen()` / `dlsym()` : le build normal n'exige toujours ni headers GTK, ni lien GTK, ni `pkg-config gtk4` ;
- ajoute `available()` / `init()` récupérables, la propriété du thread principal et l'exclusion mutuelle explicite GUI/ncurses ;
- ajoute la première API fenêtre/box/label/bouton, l'ownership Lua par le parent, l'invalidation via `destroy` GTK, les callbacks de bouton protégés, un réveil GLib borné et le dispatch différé des signaux Babet ;
- garde les erreurs de callback dans `lua_pcall` et les signale sans dérouler la pile GTK ; les handles morts échouent avec un diagnostic Lua contrôlé ;
- ajoute les tests isolés du chargeur via faux GTK et une régression runtime post-build couvrant callbacks, récupération, durée de vie, `--create-exe` mono-fichier, suppression des sources et absence de dépendance GUI GTK/GObject/GLib directe ;
- préserve explicitement l'exception de déploiement : seules les applications générées utilisant `babet.gui` exigent GTK 4 sur la cible ; tout usage non-GUI de Babet reste autonome ;
- diffère tout second backend et tout élargissement important de GTK jusqu'à validation complète de ce MVP sur les architectures supportées.

### Durcissement post-audit GUI / embedding

- conserve résident jusqu'à la fin du processus tout DSO GTK ouvert avec succès,
  y compris lorsqu'une validation de symbole requis échoue, et mémorise le
  résultat du chargement afin que les appels suivants à `gui.available()` ne
  rouvrent pas GTK ;
- refuse explicitement `gui.run()` depuis une coroutine Lua, même lorsqu'elle
  s'exécute sur le thread OS principal de Babet ;
- donne au signal GTK `clicked` sa propre référence de durée de vie
  `WidgetState`, libérée par `GClosureNotify` lorsque le handler n'est plus
  utilisé ;
- conserve le linkage SDK ordinaire sans exigence `--gc-sections` et ajoute une
  validation distincte qui relie puis exécute le même hôte SDK externe avec
  `-Wl,--gc-sections` ;
- la campagne finale `./run_tests.sh --release` est entièrement verte :
  ASan+UBSan OK, build normal OK, réseau 11/0/0 WARN, contrats GUI runtime 35/0,
  widgets 31/0, loader GTK 11/0, embedding structurel 236/0, embedding runtime
  normal 18/0, dossier 3810/0, embarqué 3796/0, embarqué-via-PATH 3796/0 et
  9/9 modes top-level. Le binaire x86_64 normal strippé mesure 13 843 016 octets.

## [2.23.0] - 2026-08-25

### Taille / GC de sections en production

- clôt la campagne Candidate 10/11 et adopte dans le build normal `-Wl,--gc-sections` ainsi que `-ffunction-sections -fdata-sections` pour l'OpenSSL 3.5.8 vendored ; le sectionnement des sources propres à Babet reste explicitement refusé après un gain marginal de seulement 61 440 octets ;
- le témoin OpenSSL de production reconstruit reproduit A à l'octet près (14 445 384 octets), tandis que D mesure 13 842 952 octets : 1 720 640 octets gagnés face à la baseline Candidate 11 (−11,06 %) et 1 154 176 octets de moins que le binaire 2.22.2 publié (−7,70 %) sur la machine x86_64/GCC 13.3 de référence ;
- protège cette adoption par un contrat CMake permanent, une empreinte du contrat `Configure` OpenSSL qui invalide automatiquement les caches construits avec d'autres flags, un contrôle runtime du vrai link final et de `configdata.pm`, et conserve les tests exacts des six symboles C exportés ainsi que la matrice TLS/PQC ;
- le bootstrap OpenSSL normal construit désormais `build_libs` plus le CLI de validation vendored `apps/openssl`, sans la suite de tests OpenSSL ; le runner d'intégration rejoue le benchmark TLS baseline/A/D dans les six ordres possibles, calibre la durée des échantillons pour éviter les mesures sous les 100 ms dominées par l'ordonnanceur, applique le seuil inchangé de 10 % aux médianes globales et appariées par bloc, et relance automatiquement avec une charge plus longue si le bruit reste trop élevé.

### Validation finale du durcissement post-audit

- La validation exacte de release 2.23.0 après le garde des tags ABI à largeur fixe est entièrement verte : embedding ASan/UBSan 10/0, embedding normal 16/0, runtime plugins natifs 6/0, dossier 3810/0, embarqué 3796/0, embarqué-via-PATH 3796/0, 9/9 modes top-level et smoke tests réseau 11/0/0 WARN. Le préflight structurel embedding atteint 230/0 et la régression FLTK optionnelle reste verte.
- La validation sanitizer de release a révélé que les enums C publics `babet_status` / `babet_value_type` pouvaient déclencher un UB d'enum côté C++ avant le rejet d'une valeur numérique inconnue. Ils deviennent des tags ABI `uint32_t` de largeur fixe avec les mêmes constantes nommées, et le smoke embedding exerce explicitement le rejet des valeurs/statuts inconnus sous UBSan. Les valeurs numériques de l'ABI v1 sont figées à la compilation et le préflight embedding dérive les ensembles de tags publics pour imposer leur couverture exhaustive par les validateurs/noms/convertisseurs, remplaçant la protection `-Wswitch` volontairement perdue avec l'ABI C à largeur fixe.
- Une revue de release complémentaire documente aussi la perte volontaire de séparation de types à la compilation entre les deux familles de tags `uint32_t`. Des mutations de test prouvent le nouvel invariant exécutable : ajouter un statut ou un type de valeur sans mettre à jour tous les validateurs/noms/convertisseurs requis fait échouer le préflight embedding en listant précisément les handlers manquants.
- La seconde revue indépendante des Lots 10/11 confirme les six corrections du premier audit et conclut que le code est prêt à publier.
- La campagne mainteneur finale passe les contrats fonctions hôte à 58/0, plugins natifs à 108/0, embedding à 230/0, le runtime plugins à 6/0, le runtime embedding à 16/0 et conserve 3810/0 en dossier, 3796/0 en embarqué, 3796/0 via PATH et 9/9 modes.
- Trois derniers détails de contrat sont fermés avant publication : seuls les suffixes versionnés numériques `.so.N[.N...]` sont acceptés, le champ ABI v1 `reserved` doit rester à zéro et les callbacks C++ d'exemple restent locaux au DSO au lieu d'être exportés.
- Le contrat documente aussi explicitement que les longueurs annoncées par un plugin font partie du modèle de confiance : Babet les borne mais ne peut pas vérifier la taille réellement lisible derrière un pointeur fourni par le plugin. Les mesures finales sont de 15 522 632 octets pour le CLI strippé (+525 504 octets par rapport à la base 2.22.2 publiée) et 15 349 512 octets pour le compagnon FLTK strippé ; FLTK reste statique et le CLI normal conserve zéro dépendance GUI runtime.

### Plugins natifs (Lot 11)

- rouvre les Lots 10/11 pour durcissement post-audit avant publication : les callbacks C++ de plugin utilisent désormais un type distinct `babet_plugin_callback_v1` déclaré `noexcept` en C++, et les exemples/fixtures officiels interceptent leurs exceptions dans le plugin au lieu de compter sur un rattrapage non fiable entre runtimes C++ liés séparément ;
- rend les callbacks hôte embedding, les fonctions plugin et `babet.plugin.load()` utilisables depuis les coroutines Lua grâce à une identité runtime stockée dans le registre Lua partagé ; l’enregistrement `babet.host` utilise maintenant des accès raw et un ownership reserve/commit pour qu’un `__newindex` hostile ne puisse pas conserver une closure pendante ;
- durcit l’ABI plugin encore expérimentale avec noms/métadonnées à longueur explicite et stride explicite des déclarations de fonctions, dédoublonnage par fichier sous-jacent puis handle `dlopen()`, prise en charge de `.so.<version>`, et suppression du drapeau interne `result_set` inutilisé ;
- ajoute des régressions pour le refus à la compilation d’un callback C++ non-`noexcept`, l’exception C++ interceptée dans le plugin puis récupération sur le build officiel, les coroutines, hardlinks, `.so` versionnés, longueurs de noms invalides et stride forward-compatible ; CMake sonde désormais la capacité `--export-dynamic-symbol` avant d’activer les plugins natifs.
- La validation mainteneur de la Candidate 1 a atteint la régression runtime des plugins après compilation réussie, contrôle des exports ELF et absence de dépendance `libbabet.so`, puis a révélé uniquement un défaut de quoting shell dans `tools/test_native_plugin_runtime.sh` lorsque Babet se trouve sous un chemin contenant des espaces ; la Candidate 2 quote l’invocation de l’exécutable et ajoute un garde-fou structurel dédié.
- la validation mainteneur finale du Lot 11 du 25/08/2026 est verte : contrats structurels plugins natifs 74 PASS / 0 FAIL, runtime plugins natifs 4 PASS / 0 FAIL, runtime embedding 16 PASS / 0 FAIL, packaging 8 PASS / 0 FAIL, campagne normale toujours à 3810/0 en mode dossier + 3796/0 embarqué + 3796/0 embarqué via PATH avec 9/9 modes, et CLI strippé à 15 510 344 octets (+513 216 octets par rapport à la base 2.22.2 publiée) ; la régression FLTK séparée reste verte avec `host_updates=2`, un compagnon strippé de 15 337 224 octets, FLTK statique et zéro dépendance GUI dans le CLI normal.
- ajoute une ABI de plugin natif v1 Linux volontairement minuscule dans `include/babet/plugin.h` : un descripteur `babet_plugin_query_v1()` avec nom/version/fonctions copiés et le type scalaire `babet_host_function` existant ; aucun `lua_State`, objet STL/RTTI, exception C++ ou propriété d'allocation ne fait partie de l'ABI ;
- ajoute `babet.plugin.load(path)` explicitement dans l'état principal du CLI normal. Le loader canonicalise un fichier régulier `.so`, utilise `dlopen(..., RTLD_NOW | RTLD_LOCAL)`, valide l'ABI et renvoie une table locale `plugin.functions` sans injecter de noms globaux ;
- conserve chaque plugin chargé avec succès jusqu'à la fin du processus et refuse un second chargement du même chemin canonique ; les applications `--create-exe`, les workers et les hôtes d'embedding externes ne disposent que d'un refus contrôlé, ce qui préserve le contrat mono-fichier et n'impose pas une politique ELF aux exécutables hôtes arbitraires ;
- exporte depuis le binaire Babet original uniquement les symboles C étroits nécessaires aux callbacks/version ; un plugin ne se lie pas et ne dépend pas d'un `libbabet.so`, tandis que ses éventuelles bibliothèques constructeur `DT_NEEDED` restent à la charge du déploiement du plugin ;
- généralise l'implémentation publique `babet_host_call_*` afin que les callbacks d'embedding du Lot 10 et les callbacks de plugin utilisent exactement le même contrat scalaire sans exposer Lua ; les erreurs possédées et la publication des résultats restent protégées contre les longjmp Lua ;
- ajoute des fixtures/exemples de plugins C et C++, dont un plugin C++ utilisant `std::string` uniquement en interne, et des régressions pour ABI incompatible, symbole absent, double chargement, valeur non supportée, refus worker/application générée, symboles exportés et absence de `libbabet.so` ;
- documente explicitement le modèle de confiance : un plugin natif est du code totalement de confiance dans le processus, sans sandbox, unload/reload, gestionnaire de paquets, résolution de dépendances, downloader, découverte `require()` automatique, extraction `/tmp` ni empaquetage de plugin au Lot 11. La réduction de taille du binaire n'est pas une motivation.

### Build / nettoyage local

- `clear_code.sh --all` supprime désormais tout l’état local généré connu et reconstruisible sans risque : `downloads/`, `dist/`, `babet-tests.txt`, `babet-fltk-tests.txt`, `MODIFIED_FILES.txt` et `GITHUB_RELEASE_*.md`, en plus des arbres normaux de build/test ;
- le nettoyage par défaut reste volontairement limité aux artefacts d’un rebuild rapide, tandis que le reset complet préserve explicitement les archives/documents utilisateur sans employer de glob générique dangereux ;
- ajout d’une régression isolée de `clear_code.sh` au préflight normal afin qu’un futur artefact généré ne puisse plus sortir silencieusement du contrat de nettoyage.

### Embedding / fonctions Lua -> hôte

- La validation mainteneur de la Candidate 1 a révélé un compteur absolu fragile dans le smoke C après le nouveau scénario de récupération ; le chemin runtime était déjà correct (la valeur binaire retournée prouvait l’exécution du callback), la régression vérifie désormais un incrément exact de +1 autour de `babet_context_call_global()`.

- ajoute la première API étroite de callbacks Lua -> hôte sous `babet.host.<nom>` avec une frontière publique C pure : `babet_host_call` opaque, arguments/résultats scalaires `babet_value`, copie immédiate des chaînes résultat/diagnostics et aucune exposition de `lua_State` ou de types ABI C++ ;
- fige explicitement durée de vie et isolation : les noms sont copiés, les mots-clés réservés Lua et les doublons sont refusés, `userdata` reste propriété de l'hôte jusqu'à destruction du contexte, les workers n'héritent pas des fonctions hôte et cette première tranche n'a volontairement aucun désenregistrement ;
- refuse toute réentrée mutante `babet_context_*` depuis un callback hôte actif avec `BABET_STATUS_REENTRANT_CALL`, et convertit les statuts hôte non OK ou exceptions C++ lancées par un callback en erreurs Lua normales sans laisser traverser d'exception la frontière C/Lua ;
- étend le smoke C aux callbacks binaires, erreurs hôte non attrapées et récupération, réentrée, enregistrement tardif/mauvais thread et isolation workers ; ajoute un smoke C++ prouvant qu'une `std::exception` lancée est contenue et que le même contexte reste réutilisable ;
- livre `HOST_FUNCTIONS_DESIGN.md` et un septième exemple C autonome dans le SDK, puis met à jour les guides embedding bilingues pour qu'un hôte externe puisse utiliser ce nouveau sens sans connaître l'arbre source ;
- réécrit le prototype FLTK séparé sur l'API publique : un clic exerce maintenant FLTK -> Lua -> `babet.host.set_button_label()` -> FLTK, tandis que l'erreur Lua volontaire du deuxième clic laisse toujours la boucle événementielle et le callback suivant utilisables.
- la validation mainteneur finale du Lot 10 du 25/08/2026 est verte : les contrats des fonctions hôte atteignent 52 PASS / 0 FAIL, le runtime embedding atteint 16 PASS / 0 FAIL, les sept exemples SDK déplacés passent, la campagne normale complète reste à 3810/0 en mode dossier, 3796/0 en mode embarqué, 3796/0 via PATH et 9/9 modes ; l'auto-test FLTK de l'API hôte rapporte `host_updates=2`, le compagnon strippé mesure 15 316 744 octets avec FLTK statique et le CLI Babet normal conserve zéro dépendance GUI au runtime.

### Documentation embedding / utilisation du SDK

- ajoute un guide pratique bilingue pour l'embedding `libbabet` à côté du contrat architectural, couvrant cycle de vie, racine de modules, marshalling scalaire, durée de vie des chaînes binaires, appels Lua directs, diagnostics, règles de thread/processus, hôtes C++ et fonctionnalités volontairement différées ;
- fournit six petits exemples C exécutables et un projet CMake autonome pour create/run/destroy, racine de recherche, valeurs scalaires/binaires, appels directs, reprise après erreur Lua et règles de cycle de vie BUSY/WRONG_THREAD ;
- embarque les guides et exemples dans le SDK d'embedding déplaçable lui-même et étend la validation runtime pour configurer, compiler et exécuter ces exemples après déplacement du SDK hors de l'arborescence source ;
- documente correctement la compatibilité Linux/glibc sans confondre la métadonnée ELF `GNU/Linux 3.2.0` avec une baseline glibc, et affiche pendant la validation embedding la plus haute exigence `GLIBC_*` mesurée pour le CLI maintenu et l'hôte SDK externe fraîchement lié.
- la validation mainteneur finale du Lot 8 du 25/08/2026 passe le préflight embedding à 199 contrats, la régression du builder SDK à 7/7 et les six exemples documentaires du SDK déplacé ; le bloc runtime embedding atteint 14 PASS / 0 FAIL, le binaire Babet maintenu reconstruit et l'hôte SDK fraîchement lié mesurent tous deux `GLIBC_2.38` comme plus haut symbole glibc versionné requis dans cet environnement, et la campagne normale complète reste verte à 9/9 modes.

### Architecture / GUI optionnelle

- consigne la décision d’architecture du Lot 7 sans ajouter de code GUI au runtime Babet normal : une future GUI sera un hôte compagnon séparé consommant le SDK `libbabet` autonome, afin que le CLI, le bootstrap normal et le contrat `--create-exe` existant conservent zéro dépendance GUI ;
- retient FLTK 1.4.x comme premier backend à prototyper, avec wxWidgets 3.2.x comme premier repli si l’intégration de widgets natifs devient plus importante que le déploiement minimal ; GTK 4 et Qt 6 sont comparés explicitement mais ne sont pas retenus comme hôte GUI Babet par défaut ;
- impose de mesurer la taille et la fermeture des dépendances d’un vrai prototype avant de transformer la préférence FLTK en dépendance produit durable, tout en gardant les plugins `.so` génériques, l’exposition de `lua_State *` et une ABI large de callbacks hors périmètre ; ajoute `GUI_STUDY.md` et un préflight structurel protégeant ces décisions.

### Packaging

- corrige le fixture de smoke test des appels d’embedding afin que les fonctions Lua exercées par `babet_context_call_global()` soient réellement définies avant leur invocation ; ajoute des garde-fous structurels pour chaque fixture d’appel direct.
- étend le marshalling scalaire expérimental de `libbabet` avec `babet_context_call_global()` : appelle une fonction globale Lua de l’état principal avec des arguments scalaires binaires sûrs et exactement un résultat scalaire, tout en conservant les erreurs Lua protégées, le rejet hors thread et le refus explicite des résultats structurés.
- les applications générées refusent désormais `--create-exe` / `-c` avant l'exécution de leur `main.lua` embarqué ; il faut utiliser le binaire Babet original pour créer un autre exécutable ;
- le refus réutilise directement la détection existante du `main.lua` embarqué et n'introduit aucun marqueur parallèle d'exécutable généré ;
- ajoute des régressions de packaging ciblées couvrant le builder copié/renommé, l'exécution autonome avec un seul fichier, le refus dans une application générée et le fonctionnement du builder avec un `PATH` vide pour protéger le contrat d'absence de toolchain externe à l'usage.

### Modules Lua embarqués

- mise à jour du `inspect.lua` embarqué depuis le `master` courant de kikito/inspect.lua, incluant les correctifs postérieurs à 3.1.3 pour les clés correspondant à des mots-clés Lua et le parcours des cycles borné par `depth`, sans modifier localement la source amont ;
- ajout d’une régression runtime ciblée pour le module `inspect` embarqué.

### Embedding / libbabet

- la validation mainteneur finale du Lot 6 le 25/08/2026 passe le smoke de déplacement/compilation/exécution du SDK autonome avec 12 PASS / 0 FAIL et toute la campagne normale avec 3810/0 en mode dossier, 3796/0 en mode embarqué, 3796/0 en mode embarqué via PATH et 9/9 modes ; le CLI stripé mesure 15 440 712 octets (+443 584, +2,96 % par rapport à la base 2.22.2 publiée) et ne dépend toujours d'aucun `libbabet.so` au runtime.
- ajoute un SDK d’embedding statique déplaçable sous `build/embedding-sdk/` pour les builds normaux : header C public et unique `libbabet.a` aplati contenant les archives de dépendances épinglées ; ajoute un smoke C hors arborescence qui déplace le SDK dans un chemin avec espaces et le lie uniquement via un driver C++ et les bibliothèques système Linux ; corrige la validation embedding sous sanitizers afin de viser `project_build_sanitizers` plutôt qu’un ancien build normal.
- ajoute le premier échange de valeurs scalaires C ↔ Lua sans exposer `lua_State` : un `babet_value` tagué et `babet_context_set_global()` / `babet_context_get_global()` pour nil, booléens, entiers signés 64 bits, doubles et chaînes binaires ; les valeurs Lua structurées non supportées échouent explicitement et les workers restent isolés ;
- classe les racines de recherche d’embedding absentes ou non répertoires en `BABET_STATUS_INVALID_ARGUMENT`, tout en conservant les vraies erreurs d’inspection du système de fichiers comme erreurs internes ; étend le smoke test C aux chemins absents et aux fichiers ordinaires existants.
- ajoute un répertoire explicite de recherche de modules pour l'embedding, configuré une seule fois avant la première exécution, résolu en chemin absolu et partagé entre l'état Lua principal et les workers ; mutualise le helper protégé `package.path` entre CLI, workers et embedding.
- ajoute la première API C expérimentale d'embedding côté hôte avec `babet_context` opaque, statuts, helpers de version/statut, exécution de chunk, diagnostics appartenant au contexte et destruction avec nettoyage terminal ;
- construit d'abord le runtime réutilisable sous forme de `libbabet.a` statique, tout en gardant le binaire officiel `babet` autonome et sans dépendance runtime vers `libbabet.so` ;
- déplace l'implémentation exacte de `register_babet()` et le teardown Lua/curses partagé hors de `main.cpp`, afin que CLI, workers et embedding utilisent un seul runtime sans refactor architectural général ;
- limite explicitement le premier contrat exercé à un contexte d'embedding vivant par processus et à un seul thread hôte, en cohérence avec l'état process-wide des signaux, du terminal et du main thread Babet ;
- ajoute un vrai hôte de smoke test écrit en C couvrant bindings Babet, modules embarqués, workers, récupération après erreur Lua, rejet d'un second contexte, rejet du mauvais thread et recréation séquentielle, ainsi que des préflights structurels dédiés ; le contrôle du module embarqué `inspect` exerce désormais son API de table callable au lieu de supposer que la valeur du module est elle-même une fonction Lua.

### Tests et outillage

- `run_tests.sh` enregistre désormais automatiquement la sortie complète sans couleurs de chaque invocation top-level (mode normal, `--sanitizers` ou `--release`) dans le fichier stable `babet-tests.txt`, afin qu’un long journal ne dépende plus de la capacité de défilement du terminal ;
- valide tous les fixtures Lua générés des tests PTY ncurses avec `loadfile()` avant tout scénario pseudo-terminal et utilise des chaînes longues `[=[...]=]` sans collision pour les commandes shell embarquées ;
- sérialise la régression PTY timeout clavier/resize ncurses afin que SIGWINCH ne soit injecté qu’après le marqueur de timeout, supprimant une course du driver qui pouvait légitimement renvoyer `"resize"` pendant le contrôle du timeout ;
- rend déterministe la régression PTY ncurses sur le redimensionnement : sous Linux, `TIOCSWINSZ` envoie déjà `SIGWINCH` au groupe de processus au premier plan ; le driver n’envoie donc plus un second `SIGWINCH` manuel qui pouvait être observé séparément et produire un doublon logique de resize ;
- conserve Babet comme unique propriétaire des événements de redimensionnement : désactive le handler SIGWINCH interne de ncurses et utilise `resize_term()` plutôt que `resizeterm()`, car ncurses injecte volontairement un `KEY_RESIZE` avec cette dernière même sans son handler de signal interne ;
- exécute la régression PTY Ctrl-Z ncurses sous un superviseur de type shell restant dans la même session, au lieu de lancer Babet directement comme chef de session de `pty.fork()` ; cela évite un groupe de processus orphelin et valide réellement `SIGTSTP`/`SIGCONT` avec une topologie de job control comparable à celle d’un shell ;
- adapte le test OOM/RAII autonome aux nouveaux points sûrs curses avec des stubs curses neutres dédiés au test, afin de conserver l’isolation du test sans lier ncurses une seconde fois ;
- remplace le différentiel implicite entre les totaux du mode dossier et du mode embarqué par un comptage explicite des auto-tests en catégories `common`, `folder`, `embedded` et `single-run` ;
- `run_tests.sh` vérifie désormais dynamiquement que tous les PASS sont classés, que les tests communs ont le même compte dans les trois exécutions et qu’aucune catégorie spécifique ne fuit dans le mauvais mode ;
- ajoute un préflight structurel dédié au contrat de comptage, sans figer un nouvel écart numérique magique.

### Interface terminal / ncursesw

- durcit la suspension Ctrl-Z différée mise en évidence pendant la validation du Lot 7 Candidate 1 : le chemin SIGTSTP contrôlé met désormais le stop en attente pendant que SIGTSTP est bloqué, le débloque explicitement sous `SIG_DFL`, puis restaure le masque de signaux exact du thread après SIGCONT avant de réactiver curses ; cela supprime le timeout où le PTY atteignait `CURSES_TSTP_READY` sans jamais observer WIFSTOPPED.
- durcit `babet.curses.readKey()` bloquant contre la course signal-juste-avant-blocage en interrogeant ncurses par tranches internes bornées et en servant les signaux/événements terminal entre les tranches, tout en conservant les timeouts publics monotones et `readKey(0)` non bloquant.

- ajoute une petite API UTF-8 `babet.curses` basée sur ncursesw 6.6 lié statiquement : `start`, `stop`, `clear`, `refresh`, `size`, `move`, `write` et `readKey` avec touches symboliques ;
- intègre curses au handoff terminal existant des processus : un enfant interactif ou une reprise au premier plan suspend curses, possède seul le TTY, puis la restauration ncurses est différée sur le thread principal ; les appels curses et handoffs interactifs depuis un worker sont refusés, tandis que les processus workers non interactifs restent supportés ;
- conserve Babet comme autorité pour `SIGWINCH`, `SIGTSTP`/`SIGCONT` et `SIGINT`/`SIGTERM`/`SIGHUP`, avec restauration du terminal avant une terminaison contrôlée et aucun appel ncurses depuis un handler de signal ou le moniteur de fin d'enfant ;
- compile ncursesw statiquement avec checksum épinglé, sans intégration GPM runtime, et avec des fallbacks terminfo embarqués pour les terminaux Linux/xterm/screen/tmux courants afin de préserver les exécutables générés en un seul fichier ;
- fiabilise le bootstrap ncurses lorsque le chemin du checkout Babet contient des espaces en validant les auxiliaires Autoconf, en lançant le `configure` de bootstrap via un chemin relatif, en compilant d’abord les `tic`/`infocmp` ncurses 6.6, puis en générant les fallbacks depuis un workspace `/tmp` sans espaces afin que le chemin terminfo temporaire non quoté de `MKfallback.sh` ne soit jamais découpé ;
- utilise un `LC_CTYPE` UTF-8 propre au thread, `setupterm(..., &errret)` et `newterm()` pour qu'un `TERM` absent/inconnu ou un terminfo inutilisable devienne une erreur Lua au lieu d'une sortie imposée par la bibliothèque ;
- ajoute des régressions structurelles et PTY couvrant UTF-8, timeout clavier/resize, sessions répétées, fallback terminfo, erreurs Lua, restauration terminal, spawn/stop/resume interactifs, workers, Ctrl-Z/reprise, signaux contrôlés, exécutable généré autonome et absence de dépendance dynamique ncurses/tinfo.
- la validation mainteneur finale du 24/08/2026 passe la matrice PTY/runtime ncurses déterministe et toute la campagne normale (3810/0 dossier, 3796/0 embarqué, 3796/0 embarqué via PATH, 9/9 modes), avec un binaire stripé de 15 436 616 octets (+439 488, +2,93 %) et aucune dépendance dynamique ncurses/tinfo.

### Architecture / conception ncurses

- fige avant implémentation le contrat terminal ncursesw autour du registre de handoff process/spawn existant, avec un seul propriétaire du terminal, des appels curses uniquement sur le thread principal et des états explicites de restauration après enfant ;
- définit la politique Babet pour SIGWINCH/SIGTSTP/SIGCONT/SIGINT/SIGTERM/SIGHUP, le nettoyage contrôlé, la locale UTF-8 propre au thread et les limites sur les signaux fatals avant l'ajout du binding ;
- impose `setupterm(..., &errret)` + `newterm()` (jamais `initscr()`), des fallbacks terminfo communs compilés pour préserver le déploiement en un fichier et une matrice de tests PTY/intégration dédiée au Lot 5 ;
- ajoute un préflight structurel protégeant le contrat de conception ncursesw accepté.

## [2.22.2] - 2026-08-07

### Cohérence de release et outillage

- passage de la version source CMake à 2.22.2 ;
- `release.sh` tire désormais sa version exclusivement de `CMakeLists.txt` ;
- `--version` devient une assertion fail-fast et non une surcharge fictive ;
- correction du diagnostic de version du binaire ;
- ajout d'un préflight structurel du builder de release ;
- suppression des `GITHUB_RELEASE_*.md` et de `MODIFIED_FILES.txt` suivis ;
- ajout de ces artefacts temporaires au `.gitignore` ;
- modernisation de la procédure de release ;
- régénération des manuels français et anglais.

### Remplace 2.22.1

Le tag `v2.22.1` reste conservé comme historique immuable. Son arbre source
compilait encore un runtime s'identifiant comme 2.22.0. Babet 2.22.2 rétablit
la cohérence entre source, binaire, documentation, tag et artefacts générés.

Aucun changement d'API WebSocket ni de comportement runtime n'est introduit
par rapport au runtime 2.22 déjà validé.

## [2.22.0] - 2026-08-07

### Client WebSocket

- ajoute `babet.websocket.connect(url, opts?)`, client RFC 6455 natif pour
  `ws://` et `wss://` ;
- valide strictement la réponse HTTP/1.1 Upgrade : statut 101, `Upgrade`,
  `Connection`, `Sec-WebSocket-Accept`, extensions non sollicitées et
  sous-protocoles non sollicités ;
- génère chaque clé de masquage cliente avec `RAND_bytes` d'OpenSSL, y compris
  sous TLS, et fragmente les gros messages applicatifs en frames de continuation
  bornées ;
- réassemble les messages texte/binaires fragmentés en acceptant les frames de
  contrôle intercalées ; répond automatiquement aux Ping par Pong et consomme
  les Pong ;
- valide UTF-8, codes Close, bits RSV, opcodes, encodage minimal des longueurs,
  limites des frames de contrôle et interdiction du masquage côté serveur ;
- impose des plafonds indépendants `max_frame_bytes` et `max_message_bytes`
  avant qu'une longueur contrôlée par le pair puisse provoquer une grosse
  allocation ; les erreurs de protocole utilisent 1002, UTF-8 invalide 1007 et
  dépassement de taille 1009 lorsque possible ;
- les limites applicatives `max_frame_bytes` ne bloquent jamais les frames de
  contrôle RFC, qui conservent leur plafond indépendant de 125 octets ;
- ajoute `send_text`, `send_binary`, `recv`, `ping`, `set_timeout` et une
  négociation `close` complète ; le GC ferme TCP/TLS sans lancer de négociation
  potentiellement bloquante ;
- conserve les contrats réseau Babet : deadline monotone absolue, interruption
  par signaux gérés, CLOEXEC, TLS 1.2 minimum, vérification certificats, CA
  explicites, vérification hostname/IP et connexions propres à chaque worker.

### Tests et documentation

- ajoute une 45e suite d'auto-test pour les URL, options brutes strictes,
  plafonds et disponibilité dans les workers ;
- ajoute un préflight WebSocket dédié de 25 contrats ;
- ajoute un serveur Python local déterministe couvrant masquage client,
  fragmentation sortante/entrante, Ping/Pong intercalé, binaire, fermeture,
  `Sec-WebSocket-Accept` invalide, frame serveur masquée, refus avant allocation
  d'une frame surdimensionnée, frame de contrôle au-dessus d'un plafond de données
  volontairement bas, raison Close UTF-8 invalide et `wss://` local vérifié ;
- documente l'API complète en français et anglais avec un exemple de transport
  WebDriver BiDi, les précautions pour les boucles événementielles synchrones et
  les extensions/proxies/sous-protocoles/en-têtes personnalisés volontairement
  non exposés ;
- régénère les deux manuels PDF.

## [2.21.1] - 2026-08-06

### Corrections

- Refonte le parcours de `babet.find()` autour d'une pile explicite de cadres
  `std::filesystem::directory_iterator`. Chaque itérateur parent avance avant
  l'ouverture d'un dossier enfant : un enfant supprimé entre `readdir` et la
  descente ne transforme donc plus l'itérateur en `end` et ne fait plus perdre
  les frères suivants.
- Ne traite localement que les courses de disparition `ENOENT` : un enfant
  disparu est ignoré et un cadre de dossier actif disparu revient à son parent.
  Toute autre erreur de statut, d'énumération ou d'ouverture d'un enfant fait
  toujours échouer l'appel complet avec `(nil, err)`.
- Préserve l'ordre préfixe, `mindepth`, `maxdepth`, les filtres de type/regex/glob,
  les symlinks de dossiers non suivis, la sémantique d'une racine symlinkée,
  `xdev` et le comportement dans les workers.
- Ajoute une régression déterministe par `LD_PRELOAD` qui supprime un enfant au
  moment exact où libstdc++ l'ouvre via `openat`, et prouve que les deux frères
  survivants restent visibles tandis que l'enfant disparu est absent.
- Ajoute un préflight structurel dédié à la pile explicite, à l'avancement du
  parent avant l'enfant, au traitement local d'`ENOENT`, à la politique des
  symlinks, à l'injection d'exécution et aux documentations française/anglaise.

### Documentation

- Documente le contrat des disparitions sur arborescence vivante dans les
  manuels de système de fichiers français et anglais, puis régénère les deux PDF.
- Met à jour `todo_find.txt` : la course historique sans `xdev`, tracée après la
  2.21.0, est fermée par cette version.

## [2.21.0] - 2026-08-06

### Résumé

Babet 2.21.0 ajoute le confinement par système de fichiers à `babet.find()`
avec l'option stricte `xdev`. Le parcours conserve tous les défauts historiques,
laisse les points de montage étrangers visibles et élague uniquement leurs
descendants.

### Parcours du système de fichiers

- ajouter `babet.find(path, { xdev = true })`, équivalent au contrat de
  parcours utile de `find -xdev`/`-mount`, sans lancer de commande externe ;
- mémoriser le `st_dev` du dossier réellement parcouru, en suivant un éventuel
  symlink final valide de la racine conformément au contrat existant ;
- inspecter les dossiers candidats avec `lstat()` afin de ne toujours pas
  suivre les symlinks de dossiers, tout en observant le périphérique réel d'un
  point de montage ;
- ignorer uniquement `ENOENT` lorsqu'une entrée disparaît entre la lecture du
  dossier et cette inspection `xdev`, après avoir annulé la récursion en attente
  pour empêcher l'incrément de tenter d'ouvrir le dossier disparu ; toutes les
  autres erreurs restent fatales ;
- appeler `disable_recursion_pending()` avant l'avancement de l'itérateur
  lorsqu'un dossier appartient à un autre périphérique ;
- conserver le point de montage étranger lui-même comme candidat pour les
  filtres de type, regex, glob, chemin, `mindepth` et `maxdepth` ;
- ne rien changer au parcours lorsque `xdev` est absent ou explicitement faux ;
- refuser les valeurs `xdev` non booléennes avec `(nil, err)` et conserver le
  même comportement dans les états Lua des workers.

### Tests et documentation

- ajouter une régression Linux discriminante fondée sur la vraie frontière de
  périphérique `/dev` vers `/dev/pts`, qui prouve à la fois l'élagage des
  descendants et la visibilité du point de montage ;
- vérifier `xdev = false`, la validation stricte, la combinaison avec les
  filtres et le contrat identique dans un worker ;
- ajouter un préflight structurel dédié de 15 contrats, exécuté à chaque passe
  normale et sanitizer, couvrant aussi la course `ENOENT` et la sémantique
  `st_dev` des sous-volumes Btrfs et bind mounts ;
- mettre à jour les documentations FS française et anglaise, les README, les
  notes de publication et les deux manuels PDF avec des exemples simples et
  combinés.

## [2.20.0] - 2026-08-06

### Résumé

Babet 2.20.0 étend `babet.socket` aux sockets de flux Unix nommées. Les nouveaux
constructeurs réutilisent les méthodes binary-safe, les deadlines monotones,
les interruptions et la propriété RAII du module TCP, tout en ajoutant une
politique prudente pour les pathnames locaux.

### Sockets Unix

- ajouter `babet.socket.connect_unix(path, timeout?)` avec connexion non
  bloquante interne, deadline globale, interruption par les signaux gérés et
  retour typé `timeout` ;
- ajouter `babet.socket.listen_unix(path, opts?)` avec les options strictes
  `backlog`, `permissions` et `unlink_on_close` ;
- appliquer après `bind()` le mode final privé `0600` par défaut, sans suivre
  un symlink, puis vérifier que le pathname désigne toujours l'inode créé ;
  pendant ce bref intervalle, le mode initial reste filtré par l'`umask` du
  processus, donc un service sensible doit utiliser un répertoire parent privé ;
- refuser toute entrée préexistante, sans suppression automatique d'un socket
  obsolète ou d'un fichier utilisateur ;
- retirer le pathname à `close()` ou au GC uniquement s'il s'agit toujours du
  même inode socket, afin de préserver tout remplacement concurrent ;
- exposer `{ path = ... }` depuis `peer()` et `sockname()`, transmettre le
  domaine aux sockets acceptés et identifier les flux Unix dans `tostring` ;
- réserver STARTTLS aux sockets TCP, sans fermer un flux Unix lors du refus ;
- conserver `CLOEXEC`, les timeouts, les lectures bloc/ligne/EOF et les chaînes
  binaires sur les connexions locales.

### Tests et documentation

- ajouter une 44e suite couvrant validation stricte, limite `sockaddr_un`,
  permissions, cycle de vie, refus des entrées existantes, protection d'un
  pathname remplacé, GC, introspection d'adresse et échange avec un worker ;
- ajouter un préflight de 13 contrats structurels consacré aux sockets Unix ;
- mettre à jour les documentations française et anglaise et régénérer les deux
  manuels PDF.

## [2.19.0] - 2026-08-06

### Résumé

Babet 2.19.0 remplace le gigantesque `examples/main.lua` par un harnais de
régression modulaire, puis ajoute une sauvegarde SQLite cohérente fondée sur
l'API native `sqlite3_backup`. La sauvegarde est synchrone, bornée par une
unique deadline monotone et publiée atomiquement uniquement après finalisation,
fermeture et synchronisation du fichier temporaire.

### Harnais Lua modulaire

- réduire `examples/main.lua` de 21 567 lignes à un orchestrateur de 15 lignes ;
- répartir les tests existants dans 43 suites thématiques, avec un harnais
  commun conservant les compteurs, le sandbox et les helpers réellement
  partagés ;
- préserver l'ordre d'exécution et les diagnostics historiques dans les modes
  dossier, embarqué et embarqué via `PATH` ;
- isoler les environnements des suites et refuser les globals accidentels sans
  empêcher le remplacement volontaire et restauré de `arg` ;
- ajouter un préflight qui vérifie les suites atteignables, les limites
  anti-monolithe et les séparateurs explicites devant les instructions Lua
  parenthésées.

### Sauvegarde SQLite

- ajouter `db:backup(path, opts?)`, qui sauvegarde la base `main` de la
  connexion ouverte vers un chemin de fichier ;
- exposer les options strictes `timeout`, `pages_per_step`, `sleep` et
  `overwrite`, avec `timeout = 0` défini comme un seul appel non bloquant à
  `sqlite3_backup_step()` ;
- utiliser une deadline globale `steady_clock`, désactiver temporairement le
  busy handler de la source, traiter `SQLITE_BUSY` et `SQLITE_LOCKED`, puis
  restaurer le `busy_timeout` initial sur tous les chemins ;
- garantir `sqlite3_backup_finish()` par RAII et fermer systématiquement la
  connexion SQLite temporaire ;
- écrire dans un temporaire privé du même dossier, épingler le parent validé
  par descripteur Linux, synchroniser le fichier, puis publier par renommage
  atomique ou par lien sans écrasement, avec un mode final privé `0600` ;
- refuser par défaut une destination existante, réserver son remplacement à
  `overwrite = true`, et refuser les symlinks, fichiers spéciaux, parents
  symlinkés, destinations identiques à la source et fichiers compagnons SQLite
  déjà présents ;
- préserver toute destination existante et supprimer le temporaire ainsi que
  ses éventuels fichiers `-journal`, `-wal` et `-shm` après une erreur ou un
  timeout.

### Tests et documentation

- couvrir les bases vides, les données, schémas, index et triggers, la
  réouverture, la restauration, les sources WAL, une écriture concurrente
  validée pendant la copie, `SQLITE_BUSY`, `SQLITE_LOCKED` lorsque SQLite le
  reproduit, les deadlines nulles ou expirées et les chemins de destination
  invalides ;
- vérifier le nettoyage après erreur, la conservation du `busy_timeout`, la
  publication atomique et l'absence de fichier partiel ;
- ajouter un préflight structurel consacré aux contrats de sauvegarde SQLite ;
- corriger le type du pointeur de sortie du garde RAII des statements SQLite
  et le couvrir dans le préflight structurel de sauvegarde ;
- interrompre immédiatement la validation pré-release après un échec de
  compilation, tout en conservant le build normal après un simple échec de
  test propre aux sanitizers ;
- mettre à jour les documentations française et anglaise avec la signature,
  les options, les retours, les erreurs, le comportement WAL, le remplacement
  explicite et plusieurs exemples, puis régénérer les deux manuels PDF.

## [2.18.0] - 2026-08-06

### Résumé

Babet 2.18.0 complète l'API workers avec un pool borné de pthreads et d'états
Lua persistants. Les tâches utilisent les mêmes channels et le même transport
sérialisé que `workers.spawn`, mais évitent de recréer un état Lua complet pour
chaque petite opération. La version ajoute également le comptage des CPU
disponibles et un test de fin non consommant pour les jobs existants.

### Pool de workers persistants

- ajout de `babet.workers.pool(opts?)` avec un nombre fixe de workers, une file
  de tâches bornée et une borne distincte sur l'ensemble des tâches en cours ou
  en attente ;
- options `size`, `queue_capacity` et `channels`, avec validation stricte,
  valeurs par défaut dérivées du nombre de CPU et noms internes réservés ;
- ajout de `pool:submit(code, args?, timeout?)`, qui renvoie un handle de tâche
  possédant `done`, `status`, `poll` et `join` ;
- association des résultats par identifiant afin que plusieurs tâches puissent
  terminer dans un ordre différent sans perdre leur résultat ;
- synchronisation permanente de `_tasks_by_id` et `_pending` pendant la
  soumission, avec annulation conjointe des deux modifications si le message ne
  peut pas être envoyé ;
- conversion des erreurs de chargement, d'exécution et de sérialisation du
  résultat en erreurs locales à la tâche, sans arrêter le worker persistant ;
- fermeture FIFO par `pool:close`, collecte et jointure complètes par
  `pool:join`, jointures avec timeout entièrement rejouables, statistiques non
  bloquantes et annulation coopérative par `pool:cancel` ;
- aucune utilisation de `pthread_cancel()` ni terminaison forcée.

### Isolation et réutilisation

- création d'un environnement global frais pour chaque tâche, avec `_G`
  redirigé vers cet environnement afin que les affectations globales ordinaires
  ne fuient pas entre tâches ;
- réutilisation volontaire des bibliothèques, du cache `package.loaded` et de
  l'état natif des modules dans chaque worker persistant ;
- exposition dans les tâches de `worker.args`, `worker.channels` et
  `worker.cancelled()` uniquement ;
- prise en charge des channels utilisateurs partagés entre toutes les tâches du
  pool, sans fermeture automatique de ces handles.

### API workers complémentaire

- ajout de `babet.workers.cpu_count()`, fondé en priorité sur
  `sched_getaffinity()` puis `_SC_NPROCESSORS_ONLN`, avec repli garanti à `1` ;
- ajout de `job:done()`, booléen non bloquant et non consommant pour les jobs
  créés par `workers.spawn()` ;
- embarquement du code Lua interne du pool dans le binaire et régénération
  automatique de son header à chaque build.

### Tests et documentation

- couverture du pool : création, capacités, saturation, timeouts, résultats,
  erreurs de tâches, valeur non sérialisable, rollback d’une soumission échouée,
  fermeture, jointure, annulation, channels partagés, isolation des globales
  et réutilisation réelle de l'état
  Lua ;
- réutilisation par `babet.exec()` du parseur commun de séquences denses en
  accès brut, afin que `__len` et `__index` ne puissent pas modifier `argv` ;
- achèvement du balayage des lecteurs de séquences brutes dans `joinPath()` et
  les listes de sources explicites d’`archive.create()`, afin que `__len` et
  `__index` ne puissent fabriquer ni segments de chemin ni chemins sources ;
- ajout d’un garde structurel global qui refuse tout futur appel à
  `luaL_len()` ou `lua_geti()` dans les sources des bindings Lua ;
- extension de l'audit structurel C++/Lua au nouveau binding `cpu_count`, à
  `job:done`, aux invariants du pool et au parseur partagé des arguments
  d'`exec` ;
- documentation française et anglaise détaillée, exemples combinés et
  régénération des deux manuels PDF.

## [2.17.0] - 2026-08-05

### Résumé

Babet 2.17.0 termine le durcissement Linux du lancement des processus prévu
après le travail sur le cycle de vie du terminal. La version passe le runtime
embarqué à Lua 5.5.1, rend l'environnement final de l'enfant autoritaire pour
la recherche de l'exécutable, retire `execvpe()` du code après `fork()`, borne
les réservations concurrentes du terminal interactif et sépare les
responsabilités de lancement et de terminal de `process_common.cpp`.

### Lua 5.5.1

- mise à jour de Lua 5.5.0 vers Lua 5.5.1, téléchargé puis lié statiquement,
  avec le checksum SHA-256 officiel ;
- actualisation du fallback d'archive et suppression du chemin
  `lua-5.5.0` codé en dur dans le harnais OOM, qui lit maintenant la version
  déclarée par `build_local.sh` ;
- conservation de l'API Lua 5.5 et du modèle de protection OOM/RAII introduit
  en 2.15.

### Préparation du lancement dans le parent

- construction avant `fork()` de l'environnement hérité puis surchargé, de
  `argv`, `envp`, du répertoire de travail effectif et de la liste ordonnée des
  candidats exécutables pour `exec`, `spawn`, `pipeline` et `spawnPipeline` ;
- utilisation du `opts.env.PATH` final pour la recherche initiale, ce qui
  corrige l'ancienne incohérence où l'enfant recevait un `PATH` mais
  `execvpe()` en consultait un autre ;
- résolution des composantes vides et relatives de `PATH` depuis le `cwd`
  effectif de l'enfant, utilisation du défaut système `_CS_PATH` lorsque
  `PATH` est absent, sans ajouter ce défaut à l'environnement transmis ;
- conservation de la priorité Linux : poursuite après `ENOENT`/`ENOTDIR`,
  candidat ultérieur autorisé après `EACCES`, puis retour de `EACCES` lorsque
  tous les candidats utilisables ont été refusés ;
- parcours des candidats préparés dans chaque enfant en n'appelant que
  `execve()`, sans allocation ni analyse de `PATH`. Un fichier qui disparaît
  après la préparation renvoie l'erreur réelle de recherche et `ENOEXEC` n'est
  pas relancé implicitement par un shell ;
- verrouillage de `PreparedCommand` contre toute copie ou tout déplacement :
  ses vues `argv`/`envp` pointent dans ses propres chaînes et une future
  relocalisation accidentelle devient désormais une erreur de compilation ;
- sérialisation des séquences Lua par accès bruts (`lua_rawlen`/
  `lua_rawgeti`) afin que `__len` et `__index` ne puissent pas exécuter de code
  Lua au-dessus d'objets C++ vivants.

### Migration depuis Babet 2.16

Un fichier marqué exécutable mais dépourvu de shebang n'est plus relancé
implicitement avec `/bin/sh`. Il échoue désormais avec `ENOEXEC` (« Exec format
error »). Ajoutez un interpréteur explicite en première ligne, par exemple :

```sh
#!/bin/sh
```

Cette modification ne change aucune signature Lua, mais elle peut affecter les
helpers ou scripts historiques qui comptaient sur le fallback implicite de
`execvpe()`.

### Transfert de terminal borné

- remplacement de l'attente sans limite du registre terminal par une attente
  temporisée monotone de deux secondes au maximum, plafonnée par le temps
  restant de `launch_timeout` ;
- retour de `terminal handoff is busy` avant `fork()` lorsqu'un autre thread
  conserve trop longtemps une réservation, sans enfant parasite ni lancement
  silencieux sans terminal ;
- conservation de l'annulation de réservation, du propriétaire du terminal,
  du `termios` parent sauvegardé, du moniteur de l'enfant direct et de la
  récupération lors du lancement interactif suivant ;
- ajout d'une régression PTY déterministe qui bloque une réservation, vérifie
  l'échec borné et l'absence d'enfant parasite, puis prouve qu'une nouvelle
  invite interactive et l'écho du terminal fonctionnent encore.

### Structure interne et tests

- déplacement de la préparation parent dans `process_launch_internal.*` et
  maintien du registre terminal privé dans `process_terminal_internal.*`, ce
  qui réduit les responsabilités et la taille de `process_common.cpp` ;
- ajout d'un préflight C++ hors réseau pour l'environnement final, le `cwd`,
  les composantes `PATH` vides ou relatives, `ENOENT`, `ENOTDIR`, `EACCES`,
  `ENOEXEC` et la course entre résolution et `execve()` ;
- extension de la suite Lua aux quatre API processus et de l'audit structurel
  à la préparation parent, `execve()`, l'attente terminal temporisée, le
  rollback et la récupération PTY ;
- mise à jour des références processus et pipelines en français et en anglais,
  puis régénération des deux manuels PDF.

## [2.16.1] - 2026-08-05

### Correction du paquet documentaire

- régénération de `docs/manual-en.pdf` et `docs/manual-fr.pdf` depuis les
  sources Markdown finales de la 2.16.0, après le correctif de course sur le
  transfert de terminal ;
- mise à jour des exemples de version, des références de version dans les
  README et de la procédure de publication vers la 2.16.1 ;
- ajout de notes GitHub dédiées à cette version corrective ;
- aucun changement du runtime ni de l’API publique par rapport à Babet 2.16.0.

## [2.16.0] - 2026-08-04

### Résumé

Babet 2.16.0 termine l'audit Linux du cycle de vie du terminal et du contrôle
de jobs volontairement limité pour les enfants interactifs de
`babet.spawn()`. La version expose l'état suspendu, permet de reprendre un
enfant explicitement arrêté et rend le terminal de contrôle après sa fin même
si Lua n'a pas encore interrogé l'objet processus. Babet ne devient pas un
shell et `pipeline()` / `spawnPipeline()` restent volontairement non
interactifs.

### États du processus et reprise

- ajout de `process:state()`, qui renvoie `"running"`, `"stopped"`, `"exited"`
  ou `"closed"` sans modifier la table de résultat final mise en cache ;
- prise en compte de `WUNTRACED` et `WCONTINUED` par
  `process:wait([timeout])` : un enfant suspendu par `Ctrl+Z` renvoie maintenant
  rapidement `(nil, "stopped")` au lieu de bloquer une attente sans délai
  jusqu'à la fin définitive ;
- maintien de `process:is_running()` à `true` pour un enfant suspendu, car il
  n'est pas terminé et peut encore être repris ou arrêté ;
- ajout de `process:resume([foreground])` : par défaut, un enfant interactif
  raccordé au terminal récupère le premier plan ; `resume(false)` envoie
  `SIGCONT` sans transfert de terminal pour un job raccordé à des pipes ;
- retour de `"not_stopped"`, `"not_interactive"`, `"exited"` ou `"closed"`
  lorsqu'une reprise ne respecte pas ses préconditions documentées ;
- capture du `termios` enfant lorsqu'un arrêt est observé, restauration de
  l'état parent pendant la suspension, puis réapplication de l'état enfant
  avant une reprise au premier plan ;
- reprise d'un processus suspendu après `SIGTERM`, afin qu'il puisse traiter
  l'arrêt gracieux avant le fallback SIGKILL existant.

### Restitution asynchrone du terminal

- ajout d'un moniteur natif détaché pour chaque transfert de terminal
  interactif ;
- utilisation de `pidfd_open` et `poll()` sous Linux lorsque disponibles, avec
  `waitid(P_PID, ..., WEXITED | WNOWAIT)` comme fallback sans récolte ;
- restitution du groupe de premier plan et du `termios` parent sauvegardé dès
  la fin définitive de l'enfant direct, même si Lua n'a pas encore appelé
  `wait()`, `is_running()`, `state()`, `terminate()`, `kill()` ou `close()` ;
- indépendance du moniteur vis-à-vis du userdata Lua grâce à un descripteur de
  terminal dupliqué avec close-on-exec, tandis qu'un registre natif sérialisé
  possède la copie de l'état à restaurer ;
- absence volontaire de handler `SIGCHLD` : aucune API Lua, allocation, mutex
  ou opération terminal non async-signal-safe n'est exécutée depuis un signal ;
- nettoyage ultérieur idempotent : un `wait()` ou `close()` constate que le
  parent possède déjà le terminal et termine proprement son propre descripteur ;
- sérialisation des changements de propriétaire du terminal et mémorisation du
  groupe enfant exact associé à chaque transfert ;
- lorsque deux spawns interactifs se suivent avant l'ordonnancement du premier
  moniteur détaché, détection de la fin de l'enfant direct par
  `waitid(..., WNOHANG | WNOWAIT)` sans récolte, restauration de l'état parent
  sauvegardé puis validation atomique du transfert suivant ;
- vérification par chaque moniteur que son propre groupe enfant possède encore
  le terminal avant toute restauration, afin qu'un ancien moniteur ne puisse
  jamais le reprendre à un enfant interactif lancé ensuite.

### Périmètre et compatibilité

- conservation du groupe de processus enfant séparé et des signaux envoyés au
  groupe entier ;
- conservation des tables finales de `wait()`, des timeouts, des pipes, des
  redirections et du statut final mis en cache ;
- maintien de `pipeline()` et `spawnPipeline()` en mode pipe non interactif ;
- validation de la chaîne interactive réelle Babet → Yaourt → Pacman corrigée
  en 2.15.0, en plus des scénarios PTY directs automatisés ;
- maintien d'un projet Linux uniquement ; aucun port macOS ou BSD n'est prévu
  sans machines cibles ni validation reproductible.

### Tests et documentation

- remplacement de la récupération bornée après Ctrl+Z par un véritable scénario
  PTY arrêt/état/reprise, avec contrôle des lectures avant et après la remise au
  premier plan ;
- ajout d'un scénario PTY où l'enfant se termine et le parent relit stdin avant
  toute interrogation de l'objet processus, ce qui prouve la restitution
  asynchrone ;
- ajout d'un scénario PTY déterministe qui retarde le premier moniteur et lance
  immédiatement deux enfants interactifs, afin de vérifier que le second reçoit
  toujours l'entrée du terminal et que le premier moniteur ne peut pas la lui
  reprendre ;
- ajout de tests non interactifs pour `state()` / `resume()` dans la suite Lua
  principale et extension du préflight structurel à 182 contrats audités ;
- synchronisation des références processus FR/EN, README, changelogs, feuille
  de route, notes GitHub et manuels PDF.

## [2.15.0] - 2026-08-04

### Résumé

Babet 2.15.0 audite les échecs d'allocation Lua qui utilisent un saut non local
au lieu de dérouler la pile C++. Elle protège l'état RAII possédé par les
bindings pendant l'allocation des résultats Lua, corrige l'annulation d'un
worker bloqué sur une outbox pleine et rend `createFileIterator` réellement
paresseux. Aucun mode de ligne de commande n'est ajouté et le code existant qui
ne lit qu'une valeur de `iterator:next()` reste compatible.

### Sûreté entre `longjmp` Lua et RAII C++

- ajout d'un builder de résultats Lua protégé : les allocations sont exécutées
  sous `lua_pcall`, `LUA_ERRMEM` est transporté par un marqueur C++ sans
  allocation, tous les propriétaires C++ actifs sont détruits, puis l'erreur
  Lua originale est relancée ;
- ajout d'états temporaires possédés par Lua lorsque les propriétaires natifs
  doivent survivre jusqu'à la copie finale des chaînes ou tables ;
- application du modèle audité aux chemins de résultats JSON, TOML, HTTP,
  Archive, Socket, SQLite, Workers, Base64, CRC32, MD5, SHA-1, SHA-2, SHA-3 et
  BLAKE2 ;
- extension du même audit aux 14 enregistrements de processus `spawn` et aux
  15 enregistrements de pipelines synchrones ou streaming, avec allocation
  protégée des userdata et construction protégée des tables de résultats ;
- nettoyage des finalizers processus et pipeline rendu sans allocation, puis
  passage de leurs `__gc` / `__close` par des frontières silencieuses
  `noexcept` ;
- ajout d'un état de construction explicite pour les userdata Socket et Worker,
  afin qu'un échec du placement-new ne puisse jamais faire détruire par `__gc`
  un objet dont la durée de vie n'a pas commencé ;
- passage des finalizers Channel, Worker, état HTTP et FileIterator par des
  frontières silencieuses ; justification écrite du maintien direct de Signal,
  qui ne conserve aucun propriétaire C++ non trivial autour d'une allocation
  Lua ;
- correction du snapshot TOML protégé : le type natif du nœud est désormais
  testé avant `value<T>()`, car toml++ autorise certaines conversions exactes
  comme booléen vers entier ; les booléens simples, clés pointées citées,
  tableaux hétérogènes et sections imbriquées conservent donc leur type Lua ;
- conservation des erreurs de programmation, des retours ordinaires
  `(nil, err)`, des chaînes binaires, tables HTTP, limites d'archives, timeouts
  socket et contrats SQLite ;
- protection des clients, requêtes, réponses et téléchargements HTTP, arbres
  TOML, valeurs JSON, messages workers et itérateurs de fichiers contre un saut
  d'allocation Lua qui contournerait leur nettoyage ;
- achèvement de l'audit sur `exec`, `find`, `listFiles`, `deepCopyTable`, SYS,
  Compression et Inotify : les parcours natifs sont terminés avant la
  construction des tables Lua, la table source est transmise explicitement à
  la frame protégée de `deepCopyTable`, les références du registre sont
  libérées sur tous les chemins et les résultats dynamiques sont émis sous
  `lua_pcall` ;
- correction du runner de parseur protégé afin que tous les arguments Lua
  d'origine soient transmis à sa frame `lua_pcall` sans changer leurs indices ;
  les arguments et options d'`exec`, les filtres de `find`, les options de
  Compression et les segments de `joinPath` restent ainsi fonctionnels tout en
  protégeant leurs propriétaires C++ ;
- protection du parsing des sources/options Archive et de la construction de
  la table passwd de `user.get`, ce qui ferme les derniers chemins OOM de
  parsing/résultat identifiés ;
- passage de tous les anciens enregistrements plats de `main.cpp` par une
  frontière C++ commune, interdiction globale des builders `push_fail()` et
  `push_action_result()` directs dans les bindings, et protection des phases
  d'initialisation des runtimes Lua principal et workers contre un panic OOM ;
- correction de la création des handles de channels workers : stockage brut
  avec drapeau `constructed`, métatable armée avant la construction du
  `shared_ptr`, destruction `noexcept` et transfert de propriété seulement
  après l'achèvement du userdata ;
- extension du préflight structurel à 161 contrats audités et ajout d'un
  auto-test OOM piloté par un véritable allocateur Lua, qui exerce maintenant
  les vrais chemins `exec`, `listFiles` et `deepCopyTable` en plus des
  propriétaires de pile C++ et userdata possédés par Lua ;
- suppression des quinze derniers builders `push_fail()` directs dans Archive
  et Socket, afin que leurs diagnostics soient eux aussi construits sous
  `lua_pcall` tant que des chaînes, vecteurs ou propriétaires RAII sont vivants ;
- documentation de la frontière directe volontaire de `json.as_array`, qui ne
  conserve aucun propriétaire C++ non trivial, et verrouillage des userdata :
  construction de `Sock` exigée `noexcept`, destruction de `Worker` exigée
  `noexcept`, avec initialisation explicite du drapeau `constructed` dans le
  stockage brut retourné par Lua.

### Compilation C++23

- classement du répertoire d’en-têtes `toml++` comme include CMake `SYSTEM` ;
  GCC 16 ne pollue plus les builds avec les avertissements
  `-Wdeprecated-literal-operator` provenant des opérateurs littéraux de la
  dépendance 3.4.0, sans désactiver les avertissements du code Babet.

### Workers

- correction de l'interblocage garanti `cancel()` / `join()` lorsqu'un worker
  attendait indéfiniment dans `worker.send()` sur une outbox pleine ;
- l'annulation réveille maintenant les attentes de l'outbox et renvoie
  `(false, "cancelled")` uniquement si l'envoi aurait dû rester bloqué ;
- conservation du dernier diagnostic documenté : si une place est déjà libre,
  le message entre encore dans l'outbox ouverte, et les messages présents avant
  l'annulation restent drainables par le parent ;
- maintien d'une annulation coopérative, sans `pthread_cancel()` ni interruption
  asynchrone de Lua, SQLite, transactions ou sections critiques C++ ;
- maintien explicite de la frontière de protocole : une commande extraite de
  l'inbox mais pas encore livrée lorsque l'annulation devient visible est
  abandonnée plutôt qu'exécutée après l'annulation ;
- ajout d'une régression déterministe de capacité 1 qui remplit l'outbox, bloque
  un second envoi, annule, rejoint avec délai puis draine le premier message.

### `FileIterator` paresseux

- remplacement du préchargement dans un `std::vector<std::string>` par un
  `directory_iterator` ou `recursive_directory_iterator` natif conservé dans
  le userdata Lua ;
- déplacement du parcours dans `iterator:next()` : la création ne parcourt plus
  tout l'arbre et ne garde plus tous les chemins en mémoire ;
- extension de `next()` avec `(chemin, nil)`, `(nil, err)` ou `(nil, nil)` à la
  fin normale ; les appels qui ne lisent que la première valeur gardent leur
  comportement historique, tandis que le nouveau code distingue une erreur de
  parcours différée de la fin ;
- conservation des règles sur fichiers réguliers et symlinks, arguments
  stricts, fermeture explicite, nettoyage GC et erreur Lua après fermeture.

### Diagnostic du `spawn` interactif

- maintien inchangé du moteur de terminal 2.14.0 : la régression PTY directe et
  une couche `sudo` facultative contrôlée ne reproduisent pas une seconde
  défaillance de groupe de premier plan ;
- affichage du chemin canonique du binaire Babet et de son SHA-256 à chaque test
  PTY, afin de ne pas confondre un runtime copié ou embarqué ancien avec le
  binaire compilé par la campagne de release ;
- conservation du délai anti-blocage et des scénarios de lecture directe,
  timeout, signal, arrêt, rafraîchissement d'état et restauration du terminal ;
- enregistrement du blocage interactif réel yaourt vers pacman comme non
  résolu : la 2.15.0 ne prétend pas corriger cette chaîne sans reproducer rouge
  identifiant le véritable groupe de processus au premier plan.

### Validation et documentation

- intégration de l'auto-test OOM/RAII Lua et du diagnostic PTY étendu dans les
  chemins normal et ASan/UBSan ;
- mise à jour synchronisée des références françaises et anglaises FS, Workers
  et processus, README, procédure de release, feuille de route, notices,
  changelogs, notes GitHub et manuels PDF ;
- plateforme Linux et versions des dépendances vendorisées inchangées.

## [2.14.0] - 2026-08-03

### Résumé

Babet 2.14.0 termine le chantier audité des frontières d’exception C++ pour les
quatre derniers modules de bindings publics et corrige la prise de contrôle du
terminal par les enfants interactifs de `babet.spawn`. Aucune fonction Lua,
option ou contrat de retour ordinaire n’est ajouté ni supprimé.

### Frontières d’exception Lua/C++

- ajout d’un cœur commun de classification distinguant `std::bad_alloc`, une
  autre `std::exception` et une exception C++ inconnue, sans jamais les laisser
  traverser les frames C de Lua, et détruisant l’exception interceptée avant de
  demander à Lua d’empiler le diagnostic ;
- protection des deux fonctions `babet.compression`, en conservant le nettoyage
  RAII des descripteurs source et des sorties temporaires non publiées ;
- protection des six fonctions SYS plates : `which`, `env`, `setenv`,
  `hostname`, `uname` et `pid` ;
- protection de `babet.user.get` et `babet.user.exists` autour de leurs buffers
  NSS dynamiques et chaînes de diagnostic ;
- protection de la fabrique inotify, de `add`, `read`, `remove`, `close` et
  `__tostring`, avec une frontière `catch (...)` dédiée à `__gc`, sans
  allocation ni retour d’erreur ;
- traduction d’un échec d’allocation inattendu en `(nil, "<module>: out of
  memory")`, des autres exceptions standard en `(nil, "<module>: internal
  failure")` et des exceptions non standard en `(nil, "<module>: unknown
  internal failure")` ;
- conservation des erreurs de programmation sur leur chemin d’erreur Lua et de
  tous les retours ordinaires de succès, d’erreur runtime, de timeout,
  d’interruption et de NSS.

### Processus interactifs avec `babet.spawn`

- conservation du groupe de processus séparé de l’enfant, afin que
  `terminate()`, `kill()` et `close()` continuent de cibler aussi ses
  descendants ;
- lorsqu’un `stdin = "inherit"` désigne le terminal de contrôle dont Babet
  possède le premier plan, transfert synchronisé de ce terminal au groupe
  enfant seulement après la création effective de son groupe ;
- ajout d’un pipe de synchronisation `CLOEXEC` empêchant l’enfant de lire avant
  le `tcsetpgrp()` du parent et donc d’être suspendu par `SIGTTIN` ;
- restitution du premier plan et des attributs `termios` initiaux après
  `wait()`, `terminate()`, `kill()`, `close()`, le ramasse-miettes ou un échec
  de lancement ;
- blocage local de `SIGTTOU` autour des changements de groupe de premier plan,
  sans modifier le masque de signaux durable du processus ;
- absence de changement pour les flux capturés, les redirections vers fichier
  ou `/dev/null`, et un `stdin` hérité qui n’est pas un terminal ;
- les signaux générés par le terminal, notamment `Ctrl+C`, atteignent le groupe
  enfant de premier plan et conservent la convention de résultat
  `128 + signal`.

### Tests et documentation

- ajout d’un test de non-régression sous véritable pseudo-terminal : première
  lecture par le parent Lua, seconde lecture par l’enfant avec les trois flux
  hérités, contrôle d’un `wait(timeout)` suivi d’une reprise normale, livraison
  de `Ctrl+C`, vérification du code 130, suspension réelle par `Ctrl+Z`,
  récupération bornée par `kill()`, restauration après interrogation
  `is_running()`, modification puis restauration des attributs du terminal, et
  délai maximal anti-blocage ;
- documentation explicite de l’absence de job control complet, de la nécessité
  d’observer ou fermer un enfant terminé avant une nouvelle lecture du parent,
  et du caractère non interactif de `pipeline()` / `spawnPipeline()` ;
- intégration de ce test PTY aux validations normales et ASan/UBSan ;
- ajout d’un autotest autonome compilé couvrant le succès, `std::bad_alloc`,
  `std::exception` et une exception inconnue, tout en vérifiant que chaque
  rapporteur de diagnostic s’exécute après la sortie du `catch` C++ actif ;
- ajout d’un préflight de release exigeant une frontière pour chacune des 17
  fonctions auditées et refusant les anciens enregistrements directs ;
- aucune injection dans le binaire de production : l’autotest exerce le cœur
  commun dans son propre exécutable temporaire ;
- mise à jour des README anglais et français, références de modules, procédure
  de release, `todo`, en-tête des notices tierces et notes de release 2.14.0.

## [2.13.0] - 2026-08-03

### Résumé de la version

Babet 2.13.0 ajoute un helper SQLite de savepoint assisté et imbriquable. Les
scripts peuvent maintenant isoler une unité de travail récupérable sans
inventer d'identifiant SQL ni associer manuellement `ROLLBACK TO` et `RELEASE`,
y compris dans une transaction assistée ou manuelle déjà ouverte.

### Helper de savepoint imbriqué

- ajout de `db:savepoint(callback)`, qui renvoie `true` puis toutes les valeurs
  d'un callback terminé normalement, y compris `nil` et `false` explicites ;
- génération intégrale des identifiants de savepoint dans Babet, à partir d'une
  séquence monotone propre à la connexion et sans identifiant SQL contrôlé par
  l'utilisateur ;
- prise en charge des savepoints autonomes, dans `db:transaction()`, dans une
  transaction SQL manuelle et récursivement dans d'autres helpers ;
- maintien de `db:in_transaction()` à `true` pendant un savepoint autonome et
  conservation de la transaction externe après le `RELEASE` interne ;
- conversion des erreurs Lua du callback en `(nil, err)` après `ROLLBACK TO`
  puis `RELEASE`, afin qu'un helper interne en échec n'annule que son travail ;
- abandon des résultats du callback lorsque le `RELEASE` du savepoint le plus
  externe échoue, puis tentative du même nettoyage avant de renvoyer l'erreur
  SQLite ;
- refus de `db:close()` pendant tout callback de savepoint, sans modifier les
  règles du helper de transaction de la 2.12.0.

### Sûreté aux exceptions et récupération de l'état

- suivi de la profondeur active et de la séquence de noms sur chaque connexion
  native, sans état global ;
- ajout d'une garde RAII d'urgence sans allocation, qui tente `ROLLBACK TO` puis
  `RELEASE` si une exception C++ s'échappe après `SAVEPOINT` ;
- détection des callbacks qui terminent explicitement la transaction avant
  toute tentative de nettoyage, avec une erreur stable unique, sans identifiant
  généré ni répétition de `no such savepoint` ;
- réduction des noms générés à la forme locale `babet_sp_<séquence>`, sans
  adresse native, et contrôle explicite de chaque résultat de formatage ;
- réservation de la pile Lua avant la prise de possession du savepoint et appel
  du callback avec `lua_pcall`, afin qu'un longjmp Lua ne contourne pas le
  nettoyage natif ;
- maintien de tous les points d'entrée publics sous la frontière d'exception
  SQLite commune et vérification de la réutilisation après erreurs du callback,
  du `RELEASE` et d'une contrainte différée.

### Tests et documentation

- ajout de 37 assertions couvrant valeurs normales, `nil`/`false` explicites,
  rollback du callback, réutilisation, trois niveaux imbriqués, échecs intérieur
  et extérieur, transactions assistées et manuelles, contraintes différées au
  `RELEASE` et au `COMMIT` externe, `ROLLBACK` explicite dans le callback sur
  les chemins de retour normal et d'erreur Lua, arité stricte, connexion
  fermée, refus de fermeture et workers ;
- enregistrement d'une sonde rouge avant implémentation, puis compilation du
  `sqlite.cpp` final en C++23 avec `-Wall -Wextra -Werror` et exécution de la
  campagne Lua complète avec un binaire entièrement lié ;
- enrichissement synchronisé des chapitres SQLite français et anglais avec des
  exemples distincts : autonome, rollback, imbrication, transaction et
  contrainte différée ;
- mise à jour des métadonnées de version, README, procédure de publication,
  notes GitHub et manuels PDF pour 2.13.0.

## [2.12.0] - 2026-08-03

### Résumé de la version

Babet 2.12.0 étend la surface SQLite auditée avec trois compteurs propres à la
connexion et deux options d'ouverture strictes. L'ouverture en lecture/écriture
reste le comportement par défaut ; un script peut maintenant demander un
handle réellement en lecture seule et activer les clés étrangères avant la
première instruction, sans SQL de configuration.

### Options de connexion SQLite

- ajout de l'option booléenne stricte `opts.readonly`, fondée sur
  `sqlite3_open_v2(..., SQLITE_OPEN_READONLY, ...)` ; elle ne crée jamais une
  base absente et SQLite refuse les écritures via le handle obtenu ;
- conservation des flags historiques `READWRITE | CREATE` lorsque `readonly`
  est absent ou vaut `false` ;
- ajout de l'option booléenne stricte `opts.foreign_keys`, configurée
  directement sur chaque connexion native avant WAL ou le SQL utilisateur ;
  son défaut explicite à `false` conserve le comportement précédent ;
- combinaison possible de `readonly` avec `busy_timeout` et `foreign_keys`,
  mais refus de la combinaison contradictoire
  `readonly = true, wal = true` avant l'ouverture d'un handle natif ; précision
  que seul le changement de mode est refusé, pas la lecture d'une base déjà en
  WAL ;
- conservation d'une lecture brute et stricte des options : champs inconnus,
  clés non chaîne, valeurs fournies par une métatable et valeurs non booléennes
  restent refusés.

### Compteurs de connexion

- ajout de `db:last_insert_rowid()` avec la valeur ROWID signée 64 bits propre
  à la connexion SQLite ;
- ajout de `db:changes()` et `db:total_changes()` via leurs APIs SQLite 64 bits,
  avec retour sous forme d'entiers Lua ;
- documentation et test du cas où `INSERT OR IGNORE` réussit avec zéro
  modification tandis que `last_insert_rowid()` conserve le ROWID de
  l'insertion précédente ;
- application de l'arité exacte et du contrat de connexion fermée aux trois
  méthodes ;
- exposition des mêmes méthodes et options d'ouverture dans les états Lua des
  workers.

### Durcissement hérité du module d'archives

- extension de la frontière d'exception C++ de `read()` aux six points d'entrée
  publics du module, afin qu'aucune exception d'allocation ou autre exception
  C++ ne traverse la frontière Lua ;
- ajout d'un état explicite de complétude pour l'entrée sélectionnée dans le
  sink TAR en mémoire, puis contrôle final par `read()`, symétrique avec le
  contrôle du nombre d'octets du chemin ZIP ;
- nouvelle vérification que le journal fixe `babet-tests.txt` est ignoré par
  Git et absent des deux archives de livraison.

### Tests et documentation

- ajout de 36 assertions ciblées couvrant types et combinaisons d'options,
  lecture/écriture/création en lecture seule, clés étrangères activées ou non,
  valeurs initiales, cumulées et supérieures à 32 bits des compteurs,
  statements multi-lignes, handles fermés, arités strictes, insertions
  ignorées, échec d'une clé étrangère différée au `COMMIT` et disponibilité dans
  les workers ;
- preuve du passage rouge vers vert : 0 PASS / 5 FAIL avant l'exposition de la
  surface publique, puis 5 PASS / 0 FAIL avec l'implémentation ;
- enrichissement synchronisé des chapitres SQLite français et anglais avec un
  exemple distinct pour chaque option et compteur, puis des exemples combinés
  pour une connexion d'écriture, un lecteur et les trois compteurs ;
- mise à jour des métadonnées de version, README, procédure de publication,
  notes GitHub et manuels PDF pour 2.12.0.

## [2.11.0] - 2026-08-02

### Résumé de la version

Babet 2.11.0 ajoute la lecture bornée d’une entrée d’archive en mémoire avec
`babet.archive.read()`. L’API conserve les noms bruts, rend les doublons
explicitement désambiguïsables par index, borne les octets réellement produits
et n’effectue aucune écriture. Le contrat enrichi de `archive.list()` introduit
en 2.8.0 reste inchangé et sert directement de catalogue à cette nouvelle
lecture.

### Lecture binaire bornée

- ajout de `babet.archive.read(archive, nom_ou_index [, opts])`, avec retour
  strict `(chaîne_binaire, nil)` ou `(nil, message)` et prise en charge des
  fichiers vides, octets NUL et données non UTF-8 ;
- sélection sensible à la casse par nom brut exact ou par index 1-based exposé
  par `archive.list()` ; refus d’un nom brut présent plusieurs fois et
  possibilité de choisir explicitement chaque occurrence par index ;
- absence de tri, déduplication, normalisation Unicode ou assainissement de
  chemin : une entrée régulière au nom dangereux peut être lue comme donnée
  sans jamais devenir un chemin de destination, tandis que `valid_utf8` et
  `safe_path` restent exposés par `list()` ;
- refus des répertoires, liens symboliques ou physiques, FIFO, sockets,
  périphériques, types inconnus, entrées ZIP chiffrées, méthodes ZIP non prises
  en charge et fichiers TAR sparse ;
- ajout de l’option entière stricte `max_size`, à 8 Mio par défaut et 256 Mio
  au maximum, indépendante des six limites globales déjà partagées par les
  autres lecteurs d’archives ;
- contrôle précoce de la taille annoncée, puis contrôle du nombre d’octets
  réellement remis par le callback de décompression, y compris lorsqu’un ZIP
  mensonger annonce une taille inférieure à sa sortie réelle ;
- copie directe vers un tampon préalloué borné : aucun agrandissement et aucune
  allocation sur le chemin de copie nominal du callback C de miniz ou du sink
  TAR.

### Formats, intégrité et workers

- parité complète pour ZIP, TAR brut, TAR gzip, TAR xz, TAR bzip2 et TAR zstd,
  avec détection par contenu et fonctionnement identique dans les états Lua des
  workers ;
- décompression complète et vérification CRC du payload ZIP sélectionné ;
- conservation du modèle TAR en deux passes : inspection et consommation
  intégrales, comparaison de chaque en-tête lors de la seconde passe,
  transmission en mémoire de la seule entrée choisie et validations gzip/zstd
  jusqu’à la fin du flux ;
- distinction documentée avec `archive.test()`, qui reste la fonction de
  validation exhaustive de tous les payloads ZIP et du verdict global de
  sécurité ;
- frontière d’exception C++ dédiée au nouveau point d’entrée Lua, distinguant
  manque de mémoire, exception standard et exception inconnue.

### Tests et documentation

- ajout de 61 assertions fonctionnelles dédiées couvrant sélection par nom et
  index, doublons ZIP/TAR, noms dangereux et non UTF-8, données binaires et
  vides, liens refusés, limites exactes et invalides, sortie décompressée
  mensongère, CRC corrompu, options/arités strictes, six formats, workers et
  absence de temporaires ;
- validation ciblée du nouveau lot à 64 PASS / 0 FAIL avec les trois contrôles
  d’enregistrement du sous-module ;
- enrichissement synchronisé des manuels français et anglais avec un exemple
  distinct par mode de sélection, l’option `max_size`, les doublons, les noms
  dangereux, les workers et un exemple combinant toutes les limites ;
- mise à jour des README, métadonnées de version, procédure de publication,
  notes GitHub et manuels PDF pour 2.11.0.

## [2.10.0] - 2026-08-02

### Résumé de la version

Babet 2.10.0 achève un audit complet, de la source aux tests, de
`babet.sqlite`. La seule nouvelle API publique est `babet.sqlite.NULL` ; le
reste de la version rend explicites et impose mécaniquement les contrats
existants de connexion, statements, paramètres, cycle de vie, diagnostics et
sûreté aux exceptions.

### NULL SQL explicite et contrats de bind

- ajout du singleton lightuserdata `babet.sqlite.NULL` pour les binds nommés,
  positionnels, directs et préparés, sans relâcher la règle d'exactitude de la
  table de paramètres ;
- conservation d'une conversion volontairement asymétrique à la lecture : SQL
  `NULL` produit toujours une clé Lua absente, tandis que les INTEGER SQLite
  issus de booleans sont relus comme des entiers ;
- conservation exacte des entiers signés 64 bits et refus de NaN et des deux
  infinis avant leur arrivée dans SQLite ;
- lecture brute des paramètres nommés, afin que `__index` ne puisse ni fournir
  ni perturber un bind, et refus des types de clés non supportés, indices
  numériques sparse ou non entiers, valeurs manquantes ou en trop et
  placeholders numérotés `?NNN` ;
- distinction entre la sentinelle NULL exacte et tout autre lightuserdata, qui
  reste un type de bind non supporté ;
- refus explicite de `babet.sqlite.NULL` par JSON, les arguments/messages des
  workers et les channels, avec vérification de l'atomicité d'un envoi refusé.

### Cycle de vie, diagnostics et sûreté aux exceptions

- conservation du diagnostic SQLite de `step` avant `reset` ou `finalize` et
  utilisation du code retour lorsque `sqlite3_errcode()` est déjà devenu
  `SQLITE_MISUSE`, ce qui corrige les erreurs de contrainte après collecte du
  userdata `Db` parent ;
- passage des 19 points d'entrée Lua SQLite ordinaires par une frontière
  d'exception C++ commune et des quatre finalizers par une frontière silencieuse
  `noexcept`, afin qu'une allocation défaillante ne traverse jamais une
  `lua_CFunction` compilée comme du C ;
- mise en état finalisable de chaque handle natif avant acquisition ou transfert
  dans les chemins d'erreur de `open`, `query` direct, `prepare` et `exec`
  paramétré ;
- justification de l'absence volontaire de `Db*` brut ou d'ancrage Lua dans les
  statements temporaires et préparés : `sqlite3_close_v2` possède le cycle de
  vie de la connexion zombie jusqu'à la finalisation du dernier statement ;
- conservation du handle de connexion lorsque `sqlite3_close_v2` signale un
  échec, au lieu de déclarer fermé un handle encore possédé ;
- contrôles d'arité exacte sur l'API publique et refus par `open` des options
  inconnues, clés d'option non chaînes, mauvais types et délais hors limites.

### Tests et documentation

- ajout de cinq régressions après collecte du parent : deux utilisations réussies
  de la connexion zombie et trois diagnostics de contrainte, chacune prouvant
  par une table faible que le userdata parent a réellement été collecté ;
- ajout de 32 assertions par mode de test fonctionnel pour NULL, les options et
  arités strictes, la forme des tables de paramètres, les nombres non finis,
  les limites 64 bits, la lecture brute des noms, `?NNN`, les handles fermés et
  les refus entre sous-systèmes ;
- enrichissement des manuels SQLite français et anglais avec exemples séparés
  pour chaque option, usages de NULL explicite, règles de lecture, garanties de
  cycle de vie, diagnostics, exclusions volontaires et exemples combinés ;
- régénération des deux manuels PDF et mise à jour des métadonnées et notes de
  version pour 2.10.0.

## [2.9.2] - 2026-08-01

### Résumé de la version

Babet 2.9.2 est une version de durcissement et de couverture de non-régression
pour Babet 2.9.1. Elle ne modifie pas l'API Lua. Elle renforce la sérialisation
des workers, le nettoyage des processus et pipelines, la récupération des
transactions SQLite, les frontières d'exception HTTP/sockets, le décodage
inotify et la validation de release.

### Durcissement du build et des tests de non-régression

- extension du préflight Zstandard local sans réseau aux tests ordinaires et
  aux deux builds de validation de release ;
- correction d'un diagnostic vide lorsqu'un TAR gzip était suivi d'un seul
  octet non nul, avec vérification des cas à un et deux octets résiduels ;
- durcissement du décodage des buffers inotify : copie alignée de l'en-tête,
  contrôle des en-têtes et noms tronqués, progression bornée et test
  d'intégration vérifiant plusieurs événements dans une même lecture ;
- durcissement du helper de tests `ok_fail()`, qui refuse désormais les chaînes
  d'erreur vides ;
- audit des 132 assertions `ok_raises()` : les 36 appels qui vérifiaient
  seulement qu'une erreur Lua quelconque était levée exigent désormais un
  fragment de diagnostic stable, et le helper refuse tout nouvel appel sans
  motif non vide ;
- ajout d'un préflight hermétique de huit cas pour le décodeur inotify et d'un
  smoke test TLS vérifiant un certificat avec SAN IP via l'OpenSSL statique
  réellement lié à Babet ;
- réalignement des documentations workers française et anglaise sur la séquence
  réelle de `__gc`, avec l'étape initiale de demande d'annulation et une
  précision indiquant que le timeout de `join()` ne borne pas un futur
  `pthread_join()` déclenché par le ramasse-miettes.

### Durcissement de la sérialisation workers

- interception sans allocation C++ supplémentaire des exceptions produites
  pendant la construction ou l'encodage JSON des arguments de `spawn`, de
  `job:send` et de `worker.send`, afin qu'aucune exception ne traverse une
  `lua_CFunction` ;
- ajout d'un budget symétrique par opération, limité à 1 000 000 de valeurs
  développées et 64 Mio estimés, appliqué avant la copie des chaînes et avant
  la publication dans les queues ;
- protection contre l'amplification exponentielle provoquée par des sous-tables
  ou chaînes partagées, avec garantie qu'un message refusé n'est pas publié ;
- correction de l'ordre de traitement des entiers JSON non signés et signés ;
- ajout de tests d'intégration pour la fidélité exacte des entiers 64 bits, le
  refus de `NaN` et des infinis sur les cinq chemins de transfert, le budget
  d'octets et l'atomicité des envois refusés ;
- ajout d'un préflight hermétique pour les frontières des budgets de nœuds et
  d'octets, complété par un unique test du chemin Lua public au-delà du million
  de nœuds, activé seulement dans le mode dossier du build normal ;
- clarification du contrat de période de grâce des pipelines : tous les membres
  reçoivent `SIGTERM` immédiatement, tandis que les leaders zombies préservent
  le PGID jusqu'au signal final éventuel.

### Sûreté aux exceptions des processus et pipelines

- protection des frontières Lua de `spawn`, `exec`, `pipeline` et
  `spawnPipeline` contre toute exception C++ issue du lancement ou de la phase
  synchrone, avec diagnostics littéraux n'exigeant aucune allocation C++ ;
- ajout d'un nettoyage d'urgence sans allocation après `fork()` : fermeture des
  descripteurs, `SIGKILL` immédiat du groupe et tentative de récupération
  bornée, sans appliquer la période de grâce réservée à `terminate()` ;
- ajout de gardes RAII autour des allocations nominales de `exec()` et
  `pipeline()` - croissance des sorties, vecteurs de `poll()` et tableaux de
  statuts - afin qu'un échec d'allocation ne puisse abandonner des enfants ou
  des pipes ;
- exclusion systématique des PID déjà récupérés lors des signaux de nettoyage,
  pour ne jamais viser un identifiant recyclé ;
- déplacement de la limite de 32 étapes vers le lanceur commun et validation
  locale avant toute création de pipe ou tout `fork()` ;
- documentation explicite de l'invariant interdisant les appels Lua dans les
  régions protégées par RAII, car une erreur Lua utilise `longjmp` et
  contournerait les destructeurs C++ ;
- documentation explicite du fait que la sûreté OOM après `fork()` repose sur
  la revue structurelle, la compilation stricte et un nettoyage sans allocation,
  et non sur une injection déterministe d'échec d'allocation.

### Durcissement de l'état transactionnel SQLite

- ajout d'une possession RAII explicite après tout `BEGIN` réussi, avec
  tentative immédiate de rollback après exception C++ et remise à zéro garantie
  du marqueur de callback transactionnel actif ;
- réservation des deux cases de pile nécessaires au callback avant `BEGIN`,
  puis de la case du booléen de succès avant `COMMIT`, afin d'éviter tout
  `longjmp` Lua non protégé pendant que la garde transactionnelle est armée ;
- report du formatage de l'erreur du callback après la tentative de rollback,
  pour qu'un objet d'erreur Lua inhabituel ne puisse laisser une transaction
  ouverte ;
- conservation conjointe des diagnostics de `COMMIT` et de `ROLLBACK`, ajout
  d'une dernière tentative de rollback sans allocation C++ et signalement
  explicite si la connexion reste malgré tout dans une transaction ;
- ajout de tests d'intégration couvrant l'échec de `COMMIT` sur contrainte
  différée, le diagnostic d'échec de rollback, le retour en autocommit, la
  réutilisation de la connexion, la réutilisation d'un statement préparé après
  rollback et un itérateur de lecture restant actif pendant un commit réussi ;
- documentation du fait que la sûreté aux exceptions de `TransactionGuard`
  repose sur la revue structurelle et la compilation stricte, et non sur une
  injection déterministe de `bad_alloc` ; les tests valident les états obtenus,
  le nettoyage et la réutilisation de la connexion.

### Sûreté aux exceptions HTTP et sockets

- correction du handler d'exception HTTP qui concaténait encore une
  `std::string` après interception de `std::bad_alloc`, avec un diagnostic OOM
  littéral ne nécessitant aucune allocation C++ supplémentaire ;
- conversion des autres exceptions HTTP en diagnostic Lua sans concaténation
  C++ dans le handler ;
- ajout d'une frontière anti-exception commune à toutes les fonctions et
  méthodes publiques de `babet.socket`, empêchant toute exception C++ de
  traverser une `lua_CFunction` alors que Lua est compilé en C ;
- création du userdata propriétaire avant l'acquisition d'un FD ou d'un objet
  OpenSSL pour `connect`, `listen`, `accept` et `connect_tls`, afin qu'une erreur
  mémoire Lua par `longjmp` ne puisse abandonner une ressource sans propriétaire ;
- ajout d'une garde dédiée à `starttls`, qui restaure les flags avant le début
  du handshake et ferme le flux si une exception survient après le premier
  échange TLS ;
- ajout d'un test local vérifiant qu'une redirection HTTP vers une autre origine
  ne retransmet pas le header `Authorization` ;
- documentation du fait que la sûreté OOM des sockets repose sur la revue
  structurelle, la compilation stricte et l'analyse statique, sans injection
  déterministe de `bad_alloc`.

### Validation de la release

L'arbre exact de Babet 2.9.2 a validé :

- 3370 PASS / 0 FAIL en mode dossier sous ASan + UBSan ;
- 3357 PASS / 0 FAIL en mode embarqué sous ASan + UBSan ;
- 3357 PASS / 0 FAIL en mode embarqué via `PATH` sous ASan + UBSan ;
- 3371 PASS / 0 FAIL en mode dossier avec le build normal final ;
- 3357 PASS / 0 FAIL en mode embarqué avec le build normal final ;
- 3357 PASS / 0 FAIL en mode embarqué via `PATH` avec le build normal final ;
- 5/5 tests du préflight de bootstrap Zstandard ;
- 8/8 tests du préflight de décodage inotify ;
- 9/9 tests du préflight des budgets de sérialisation workers ;
- 11 PASS / 0 FAIL / 0 WARN dans les smoke tests réseau finaux.

L'écart d'un test entre les modes dossier normal et sanitizers est attendu :
le test workers au-delà d'un million de nœuds n'est activé qu'une seule fois,
dans le mode dossier du build normal.

## [2.9.1] - 2026-07-24

### Correctif HTTP pour les réponses chunked et sans `Content-Length`

- correction d'une régression introduite par Babet 2.9.0 lors de la
  neutralisation de la limite interne de cpp-httplib 0.45.0 : la valeur `0`
  était interprétée comme une limite nulle sur les chemins de lecture
  `Transfer-Encoding: chunked` et sans `Content-Length`, provoquant
  `http: Failed to read connection` dès le premier octet reçu ;
- remplacement de cette valeur par la plus grande valeur `std::size_t`
  représentable, de sorte que les receivers de Babet restent l'unique autorité
  pour `max_body_size` et `max_file_size` ;
- conservation des garanties existantes : aucune réponse mémoire partielle,
  destination existante préservée après erreur, temporaire de téléchargement
  supprimé et diagnostic explicite en cas de dépassement ;
- ajout de tests locaux déterministes pour les réponses chunked de 128 Kio, les
  limites exactes et juste inférieures, les téléchargements, les chunks
  fragmentés avec extensions et trailers, les réponses délimitées par fermeture
  de connexion et les flux chunked tronqués ;
- ajout de gardes indépendantes dans `smoke_test_network.sh`, exécutées par
  `run_tests.sh --release`, qui vérifient les receivers mémoire et fichier en
  HTTPS local pour le cadrage chunked, puis en HTTP local pour le cadrage par
  fermeture de connexion ;
- correction validée pour le cas réel de l'API AUR utilisé par yaourt, sans
  dépendre de ce service externe dans les tests bloquants ;
- durcissement du bootstrap de Zstandard : une installation n'est désormais
  considérée complète que si `libzstd.a`, `zstd.h` et `zstd_errors.h` sont
  tous présents ; une extraction source interrompue ou incomplète est
  automatiquement remplacée par une réextraction propre dans un dossier
  temporaire ;
- ajout d'un préflight local sans réseau à `run_tests.sh --release`, couvrant
  l'installation partielle, la source partielle, la réutilisation d'une source
  complète et le refus d'une archive source mal formée.

## [2.9.0] - 2026-07-17

### Résumé de la version

Babet 2.9.0 renforce la supervision des processus, la manipulation des données
binaires, la publication atomique de fichiers et l'orchestration concurrente
des workers. Les appels historiques à `spawn()` et aux workers restent
compatibles par défaut, tandis que les nouvelles API optionnelles suppriment le
recours à une commande Base64 externe, évitent les pipes de journaux WebDriver
non drainés, permettent des attentes bornées et un arrêt coopératif des workers, puis autorisent une
communication MPMC directe sans relais par l'état Lua parent.

### Lot A — redirections configurables de `babet.spawn()`

- passage de la version source à 2.9.0 ;
- conservation stricte des trois pipes non bloquants comme comportement par
  défaut, sans modification des appels historiques ;
- ajout des modes `"pipe"`, `"inherit"` et `"null"` pour stdin, stdout et
  stderr ;
- ajout de la fusion `stderr = "stdout"`, appliquée après la configuration de
  stdout ;
- ajout des redirections directes de stdout et stderr vers un fichier régulier,
  avec troncature ou ajout, permissions de création bornées à `0777`,
  `O_CLOEXEC`, refus de la destination finale symbolique et vérification
  `fstat()` ;
- ouverture de toutes les destinations avant `fork()`, afin qu'une erreur
  d'ouverture empêche la création du processus enfant ;
- ajout de la raison stable `"not_piped"` pour les méthodes de streaming visant
  un flux hérité, nul, fusionné ou redirigé vers un fichier ;
- ajout de tests pour toutes les validations, les chemins spéciaux, troncature,
  ajout, permissions, fusion, `/dev/null`, héritage, refus des symlinks et
  compatibilité du comportement historique ;
- enrichissement synchronisé des documentations française et anglaise avec un
  exemple distinct pour chaque mode et un exemple combiné WebDriver/daemon.

### Lot B — module Base64 natif binaire

- ajout de `babet.base64.encode(data [, opts])` et
  `babet.base64.decode(text [, opts])`, disponibles dans l'état Lua principal
  comme dans chaque worker ;
- implémentation interne sans processus externe et sans dépendance
  supplémentaire, avec chaînes Lua binaires préservant les octets NUL et les
  données non UTF-8 ;
- prise en charge des alphabets RFC 4648 standard et URL-safe via
  `url_safe` ;
- ajout du contrôle du padding à l'encodage et du décodage explicite des
  formes non paddées via `padding` et `allow_unpadded` ;
- décodage canonique strict : alphabet exact, padding final uniquement,
  longueur cohérente, maximum de deux `=`, refus des groupes tronqués et des
  bits finaux inutilisés non nuls ;
- ajout de `ignore_whitespace` pour les six espaces ASCII, sans rendre le
  décodeur permissif sur les autres octets ;
- ajout de `max_output`, limite inclusive contrôlée après validation complète
  et avant l'allocation de la sortie décodée ;
- analyse du texte en deux passes sans copie ni table de positions
  proportionnelle à l'entrée, afin de conserver les offsets d'erreur exacts
  sans multiplier la mémoire ;
- validation stricte de l'arité, des types, des clés et des options inconnues,
  avec distinction entre erreurs d'appel levées et données invalides renvoyées
  sous forme `nil, err` ;
- ajout des vecteurs RFC 4648, des 256 octets, d'un gros buffer binaire, des
  alphabets, du padding, des espaces, des limites, des erreurs canoniques et de
  l'utilisation depuis un worker aux tests de non-régression ;
- ajout de pages française et anglaise détaillées, d'exemples séparés pour
  chaque option, d'un exemple combiné URL-safe sans padding et de l'intégration
  aux manuels PDF.


### Lot C — écriture atomique générique de fichiers

- ajout de `babet.writeFileAtomic(path, data [, opts])` dans l’état Lua principal et dans chaque worker ;
- prise en charge des chaînes Lua binaires, y compris les octets NUL et les données non UTF-8, sans copie intermédiaire proportionnelle dans le binding ;
- ajout des options strictes `overwrite` (`false`), `permissions` (`0644`) et `durable` (`true`) ;
- création d’un temporaire privé `0600` dans le dossier final, boucle d’écriture complète gérant `EINTR` et les écritures partielles, `fchmod()` avant synchronisation, puis publication atomique ;
- refus de l’écrasement par défaut avec publication `linkat()` sans remplacement, et remplacement explicite d’un fichier régulier par `renameat()` ;
- parcours du parent composant par composant avec `openat()`/`O_NOFOLLOW`, refus de `..`, des parents symboliques, de la destination finale symbolique et des dossiers, FIFO, sockets ou périphériques ;
- absence de création implicite des parents et suppression au mieux de tout temporaire après une erreur antérieure à la publication ;
- synchronisation par défaut du temporaire puis du dossier parent, avec diagnostic explicite si le fichier a déjà été publié mais que la persistance du renommage n’a pas pu être confirmée ;
- ajout des tests de contenu binaire, fichier vide, écrasement, permissions, durabilité désactivée, chemins spéciaux, symlinks, types spéciaux, validations, nettoyage et utilisation depuis un worker ;
- ajout d’un chapitre français et anglais détaillé, d’exemples séparés pour chaque option, d’un exemple combiné Base64/Selenium et de l’intégration aux manuels PDF.


### Lot D — cycle de vie robuste des workers

- refus strict de toute option inconnue ou de toute clé d’option non chaîne dans `babet.workers.spawn()`, y compris les noms contenant un suffixe NUL caché ;
- ajout de `job:status()`, non bloquant et non consommant, avec les états stables `"running"`, `"done"` et `"error"` ;
- extension de `job:join(timeout?)` avec timeout en secondes sur horloge monotone, `0` non bloquant et retour `(nil, "timeout")` sans fermeture, jointure ni consommation du résultat ;
- ajout d’un signal de terminaison pthread distinct des queues, protégé contre les réveils perdus et partagé par tous les chemins de succès, d’erreur Lua ou d’exception C++ ;
- ajout de l’annulation coopérative idempotente `job:cancel()` et de `worker.cancelled()` ;
- l’annulation ferme uniquement l’inbox, réveille `worker.recv()` avec `"cancelled"`, refuse les futurs `job:send()` avec la même raison et laisse l’outbox drainable pour un dernier message ;
- distinction documentée entre `close()` — fin normale des commandes avec drainage — et `cancel()` — abandon coopératif des commandes encore en attente ;
- le garbage collector demande désormais l’annulation avant de fermer les deux queues et de joindre le thread, sans introduire de terminaison forcée dangereuse ;
- ajout de tests de statut non consommant, timeouts immédiat et borné, messagerie toujours utilisable après timeout, erreurs finales, validations, annulation idempotente, réveil d’un `worker.recv()` bloqué, abandon des commandes encore en inbox, dernier message d’outbox et observation directe du drapeau ;
- mise à jour synchronisée des documentations française et anglaise, avec exemples séparés et exemples combinés `status`/`join(timeout)`/`cancel`.


### Lot E — channels directs partagés entre workers

- ajout de `babet.workers.channel({ capacity = 64 })`, queue bornée de 1 à
  1 000 000 messages, thread-safe, FIFO, multi-producteurs et
  multi-consommateurs ;
- transmission explicite des handles par `workers.spawn(..., { channels = ... })`
  et exposition systématique de `worker.channels` dans chaque état Lua, sans
  modifier le contrat JSON de `worker.args` ;
- ajout de `channel:send(value, timeout?)`, `channel:recv(timeout?)`,
  `channel:close()` et `channel:is_closed()` avec les raisons stables
  `full`, `empty`, `timeout` et `closed` ;
- fermeture globale idempotente, réveil des producteurs et consommateurs
  bloqués, refus des nouveaux envois et drainage des messages déjà présents
  avant que `recv()` ne signale `closed` ;
- intégration à l'annulation coopérative : `job:cancel()` réveille le
  `channel:send()` ou `channel:recv()` bloqué du worker concerné avec
  `cancelled`, sans fermer le channel partagé pour les autres participants ;
- partage de la ressource C++ par références comptées : le GC d'un handle local
  ne ferme pas le channel pour les autres états, tandis que la dernière
  référence ferme et détruit proprement la queue ;
- extraction du contexte des erreurs de sérialisation workers afin que les
  diagnostics de channels identifient précisément `workers.channel.send` ou
  `workers.channel.recv` ;
- validation stricte des options, capacités, noms de channels, valeurs de
  `opts.channels`, arités et valeurs transférées, les channels restant
  volontairement non sérialisables comme messages ;
- ajout de tests parent vers worker, worker vers parent, worker vers worker,
  FIFO, `nil`, fermeture avec drainage, réveils bloqués, durée de vie des
  handles, deux producteurs/deux consommateurs et stress MPMC ;
- validation native de 100 000 messages, 2 000 courses d'annulation et
  1 000 courses de fermeture sous compilation normale, ASan+UBSan et
  ThreadSanitizer ;
- mise à jour synchronisée des README, documentations française et anglaise,
  exemples détaillés et manuels PDF.

### Validation de la version

Le candidat final a réussi :

- 3319 PASS / 0 FAIL en mode dossier ;
- 3306 PASS / 0 FAIL en mode embarqué ;
- 3306 PASS / 0 FAIL en mode embarqué via `PATH` ;
- 9/9 modes d'exécution sous ASan + UBSan ;
- 9/9 modes à nouveau avec le build normal final.

La barrière de publication complète, incluant les tests TLS locaux et les smoke
tests réseau, reste :

```sh
./run_tests.sh --release
```

## [2.8.0] - 2026-07-17

### Résumé de la version

Babet 2.8.0 complète le cycle de vie des archives avec une inspection bornée,
un test intégral d’intégrité et de sécurité, une extraction sélective et une
prévisualisation d’extraction sans écriture. Les lecteurs ZIP et TAR brut/gzip/
xz/bzip2/zstd partagent des limites strictes, des diagnostics déterministes,
la prise en charge des workers et la politique existante de confinement de la
destination.

La proposition optionnelle `archive.read()` en mémoire a été étudiée puis
volontairement différée : `extractFile()` couvre déjà l’extraction ciblée, alors
qu’une nouvelle API retournant une chaîne Lua ajouterait un autre contrat
d’allocation et de taille sans être nécessaire au thème de la 2.8.0.

### Lot 1 — inspection avancée des archives

- passage de la version source à 2.8.0 ;
- conservation de l’API historique bornée `babet.archive.list(archive [, opts])`
  et de sa table englobante `format`/`compression`/`entries`, sans ajout d’un
  itérateur redondant ;
- conservation stricte de l’ordre interne des entrées, sans tri ni
  déduplication ;
- ajout de `index` et `valid_utf8` à chaque entrée, avec conservation exacte
  des noms sous forme de chaînes Lua binaires et sans normalisation Unicode ;
- ajout des métadonnées `mtime`, `mtime_nsec`, `uid` et `gid` lorsqu’elles sont
  réellement fournies par le backend, avec `nil` explicite lorsqu’elles sont
  absentes ;
- ajout des diagnostics déterministes `duplicate`/`duplicate_of` pour les noms
  bruts répétés et `conflict`/`conflict_with`/`conflict_reason` pour les
  collisions de chemins normalisés ou fichier/répertoire ;
- ajout des agrégats `total_name_bytes`, `duplicates` et `conflicts` au résultat
  global ;
- ajout des limites strictes `max_path_length` (64 Kio par défaut, plafond
  1 Mio) et `max_total_name_bytes` (64 Mio par défaut et au maximum),
  mutualisées avec `extract()` et `extractFile()` ;
- maintien indépendant de la règle d’extractibilité à 4096 octets : un nom
  plus long peut être inspecté dans le budget de métadonnées mais reste
  `safe_path = false` ;
- bornage du graphe de préfixes utilisé pour diagnostiquer les collisions à
  100000 répertoires et 64 Mio de chemins cumulés ;
- clarification du contrat d’intégrité : `list()` inventorie et diagnostique
  les métadonnées ZIP sans décompresser tous les payloads, tandis que TAR doit
  être consommé jusqu’à son terme pour atteindre tous les en-têtes ;
- ajout de tests ZIP/TAR pour les métadonnées, l’ordre, UTF-8 invalide,
  doublons, collisions normalisées, archives fractionnées/tronquées, limites
  exactes et resserrées, workers et absence d’écriture avant extraction ;
- enrichissement systématique des documentations française et anglaise avec
  un exemple par option, des exemples combinés, des diagnostics de sécurité,
  les différences ZIP/TAR et l’usage dans les workers.

### Lot 2 — vérification complète d’intégrité et de sécurité

- ajout de `babet.archive.test(archive [, opts])`, disponible dans l’état Lua
  principal et les workers, avec retour strict `(result, nil)` ou
  `(nil, message)` ;
- détection du format et de la compression par contenu pour ZIP, TAR, TAR gzip,
  xz, bzip2 et zstd, sans aucune écriture ni création de dossier temporaire ;
- réutilisation stricte des limites `max_entries`, `max_entry_size`,
  `max_total_size`, `max_path_length`, `max_total_name_bytes` et
  `max_compression_ratio` déjà partagées par l’inspection et l’extraction ;
- validation ZIP complète des métadonnées EOCD/ZIP64, en-têtes locaux, noms,
  drapeaux, méthodes, tailles, CRC, champs ZIP64, data descriptors, bornes et
  chevauchements, puis décompression intégrale de chaque entrée non dossier ;
- consommation intégrale des TAR bruts et compressés avec vérification des
  en-têtes, checksums disponibles, troncatures, padding, corruption et données
  finales selon les garanties de libarchive, zlib, liblzma, libbz2 et libzstd ;
- verdict de sécurité strict : refus des chemins dangereux, doublons,
  collisions fichier/dossier, liens, fichiers sparse, objets spéciaux, entrées
  chiffrées et méthodes ZIP non prises en charge ;
- ajout d’un résumé déterministe `format`, `compression`, `entries`, `files`,
  `directories`, `total_size`, `archive_size`, `total_name_bytes` et `zip64` ;
- ajout de tests ZIP/TAR, archives vides, en-têtes locaux endommagés, data
  descriptors, CRC, corruption de chaque compression, limites, workers et
  absence totale d’effet de bord ;
- enrichissement synchronisé des documentations française et anglaise avec un
  exemple par limite, des exemples combinés, la distinction `list()`/`test()`
  et l’utilisation dans les workers.

### Lot 3 — extraction sélective par globs sûrs

- ajout des options strictes `include` et `exclude` à
  `babet.archive.extract()`, sans modifier `extractFile()` ni les appels
  historiques sans filtre ;
- mutualisation du parseur, de la compilation, des limites et du budget de
  calcul avec le moteur `safe_glob` déjà utilisé par `archive.create()` ;
- correspondance ancrée, orientée octets et sensible à la casse sur les chemins
  internes normalisés, avec les mêmes règles pour `*`, `**`, `?` et `\` ;
- priorité systématique de `exclude`, y compris pour l’élagage d’un répertoire
  et de tous ses descendants, même lorsque les parents sont implicites ;
- validation des types, doublons et collisions de sortie limitée aux entrées
  sélectionnées, tandis que les limites d’archive et l’analyse des en-têtes
  restent globales ;
- absence totale de création de destination lorsque des filtres actifs ne
  sélectionnent aucune entrée, et création des seuls parents nécessaires aux
  fichiers retenus ;
- ajout des champs de résultat `entries` et `skipped`, tout en conservant
  `files`, `directories`, `bytes` et `path` ;
- prise en charge identique de ZIP, TAR brut, TAR gzip, xz, bzip2 et zstd, ainsi
  que des workers ;
- ajout de tests ZIP/TAR complets pour inclusion seule, exclusion seule,
  priorité, sous-arbres, échappement, limites, sélection vide, doublons et
  collisions hors sélection, entrées dangereuses ou spéciales ignorées,
  formats compressés et workers ;
- enrichissement synchronisé de la documentation française et anglaise avec
  des exemples séparés et combinés, les effets de bord, les limites et la
  distinction entre extraction sélective et `archive.test()`.

### Lot 4 — simulation d’extraction sans modification du système de fichiers

- ajout de l’option booléenne stricte `dry_run` à `babet.archive.extract()`,
  sans l’exposer à `list()`, `test()` ni `extractFile()` ;
- réutilisation du même scan, des mêmes limites anti-bombe, des mêmes filtres
  `include`/`exclude`, de la même normalisation et du même plan de destination
  que l’extraction réelle ;
- parcours de la destination uniquement en lecture avec des descripteurs de
  répertoires, `openat`/`fstatat` et `O_NOFOLLOW`, sans `mkdir`, fichier
  temporaire, écriture, chmod, renommage, suppression ni publication ;
- ajout des compteurs `would_create`, `would_overwrite`, `would_skip` et du
  booléen `would_create_destination`, limités aux entrées explicites
  sélectionnées et absents du résultat historique d’une extraction réelle ;
- conservation stricte de la politique `overwrite` : un fichier existant reste
  une erreur sans autorisation, tandis qu’un répertoire explicite déjà présent
  est compté comme conservé ;
- vérification réelle des payloads ZIP sélectionnés vers un consommateur nul,
  avec contrôle de décompression et CRC, et seconde passe TAR intégrale sans
  transmission des données au système de fichiers ;
- maintien de la sélection vide comme opération inerte qui n’inspecte ni ne
  crée la destination, tandis qu’une archive vide non filtrée prévisualise la
  création éventuelle de sa racine ;
- ajout de tests ZIP/TAR et TAR compressés pour destination absente ou existante,
  overwrite actif ou non, filtres, limites, doublons, corruption, symlinks,
  conflits fichier/répertoire, workers et absence totale de mutation ;
- documentation explicite du caractère instantané de la prévisualisation :
  `dry_run` ne constitue pas une garantie contre les changements concurrents
  avant une extraction ultérieure.

### Audit final de publication

- audit de l’implémentation C++, de l’enregistrement Lua, de la validation
  stricte des options, des workers, des tests, des README, de l’aide en ligne,
  des scripts de build/test/release, des licences et des documentations
  française et anglaise contre le code et les tests réels ;
- confirmation que `archive.list()`, `archive.test()`, `archive.extract()` et
  `archive.extractFile()` n’exposent que leurs options et champs de retour
  documentés, `dry_run`, `include` et `exclude` restant réservés à l’extraction
  complète ;
- ajout des notes de publication dédiées `GITHUB_RELEASE_2.8.0.md` et
  finalisation de la checklist de release ;
- régénération des deux manuels PDF depuis les sources Markdown finales et
  contrôle visuel des rendus ;
- conservation des derniers résultats runtime validés : 3067 PASS / 0 FAIL en
  mode dossier, 3054 PASS / 0 FAIL en mode embarqué, 3054 PASS / 0 FAIL via
  `PATH`, et 9/9 modes sous ASan/UBSan comme avec le build normal.

## [2.7.0] - 2026-07-16

### Résumé de la version

Babet 2.7.0 ajoute une API sécurisée dédiée aux flux compressés autonomes et
étend la création d’archives aux sources explicites multi-racines ainsi qu’aux
filtres bornés d’inclusion/exclusion, tout en conservant les contrats ZIP et TAR
audités de la série 2.6.

- passage de la version source à 2.7.0 ;
- ajout de `babet.compression.compress(source, destination, format [, opts])` ;
- ajout de `babet.compression.decompress(source, destination [, opts])` ;
- prise en charge des flux autonomes gzip, xz, bzip2 et zstd ;
- détection du format de décompression par signature plutôt que par extension ;
- acceptation des membres/flux/frames concaténés valides et refus des octets
  arbitraires ajoutés en fin de flux ;
- vérification des informations d’intégrité et refus des flux corrompus ou
  tronqués ;
- traitement en streaming avec buffers bornés de 64 Kio, sans charger les
  fichiers complets dans Lua ;
- ajout de `max_output_size` pour la décompression (1 Gio par défaut, plafond
  dur de 64 Gio) ;
- épinglage des descripteurs source, refus des symlinks source/destination et
  des composants parents symlinkés, détection des destinations sur le même
  inode et revérification de la taille/des timestamps avant publication ;
- staging dans le dossier destination et publication atomique, avec
  `overwrite = false` par défaut ;
- enregistrement du module dans l’état Lua principal et les workers ;
- ajout de validations strictes et de tests binaires, fichiers vides, limites,
  corruption, données finales, symlinks, liens physiques, workers et nettoyage ;
- ajout de la documentation complète française et anglaise du module ;
- ajout de l’option stricte `level` avec des plages et valeurs par défaut
  stables : gzip 0-9 (défaut 6), xz 0-9 (défaut 6), bzip2 1-9 (défaut 9) et
  zstd 1-22 (défaut 3) ;
- refus des flottants, chaînes numériques et niveaux hors limites avant
  l’ouverture de la source, avec diagnostics propres au format et tests de
  régression ;
- extension de `babet.archive.create()` afin que son premier argument puisse
  être une table dense non vide de fichiers réguliers et répertoires explicites,
  tout en conservant le contrat historique à répertoire unique sous forme de
  chaîne ;
- placement de chaque source explicite sous son dernier composant, acceptation
  des chemins absolus sans exposer les préfixes hôte, conservation du préfixe
  des répertoires lorsque leurs entrées sont omises, et ajout de
  `result.sources` ;
- refus des listes vides, trouées ou hétérogènes, de `..`, des racines sans nom
  stable, des symlinks source ou parents, des objets non pris en charge, des
  doublons/collisions de noms racine et des destinations situées dans une
  source sélectionnée ;
- épinglage d’un descripteur racine par source, application globale des limites
  d’entrées/taille/nœuds/profondeur, tri indépendant de l’ordre de la liste et
  prise en charge identique de ZIP, TAR brut/compressé, workers, publication
  atomique et sortie déterministe ;
- ajout des tableaux denses stricts `include` et `exclude` à
  `archive.create()`, comparés de manière sensible à la casse aux chemins finaux
  de l’archive avec le moteur de glob sûr borné existant ; les exclusions
  gagnent toujours et les dossiers exclus sont élagués avant ouverture ;
- conservation des dossiers parents nécessaires aux correspondances profondes,
  prise en charge des dossiers vides sélectionnés et des archives vides valides,
  application cohérente aux sources historiques et listes explicites, et
  ignorance des objets spéciaux non sélectionnés tout en continuant à les
  refuser lorsqu’ils sont retenus ;
- bornage du filtrage à 4096 octets par motif, 256 motifs cumulés, 256 Kio de
  texte total, un million d’évaluations de motifs et un budget fixe de
  100 000 000 cellules, avec validation stricte
  des tableaux/chaînes/NUL/échappements, tests workers, parité ZIP/TAR, ordre
  déterministe et documentation française/anglaise synchronisée ;
- achèvement de l’audit final fonction par fonction des bindings C++ modifiés,
  tests Lua, exemples, documentations française/anglaise, notes de sécurité,
  procédure de publication et manuels PDF générés.

Validation fonctionnelle finale de cette version :

- 2844 PASS / 0 FAIL en mode dossier ;
- 2831 PASS / 0 FAIL en mode embarqué ;
- 2831 PASS / 0 FAIL en mode embarqué via `PATH` ;
- 9/9 modes validés sous ASan + UBSan ;
- 9/9 modes validés de nouveau avec le build normal final.

La barrière de publication exécute en plus les tests TLS locaux et les smoke
tests réseau via `./run_tests.sh --release` avant la création du tag.

## [2.6.1] - 2026-07-16

### Version de maintenance

- passage de la version patch à 2.6.1 ;
- régénération et republication des manuels PDF français et anglais afin que la
  documentation générée corresponde aux sources documentaires de la 2.6.0 ;
- aucune modification du runtime ni de l’API publique.

## [2.6.0] - 2026-07-16

### Résumé de la version

Babet 2.6.0 ajoute la prise en charge sécurisée des TAR multi-formats, des
filtres de noms bornés et une validation stricte cohérente des bindings Lua,
tout en préservant les contrats ZIP et API audités de la 2.5.0.

- passage de la version source à 2.6.0 ;
- intégration reproductible de libarchive 3.8.8 sous forme statique, à partir
  de la distribution officielle vérifiée par SHA-256 ;
- configuration initialement limitée au cœur de libarchive et aux TAR bruts,
  puis activation de gzip via une zlib statique épinglée, de xz via une
  XZ Utils/liblzma statique épinglée, de bzip2 via une libbz2 statique épinglée
  et de zstd via une libzstd statique épinglée ;
- contrôle au démarrage de la cohérence entre les en-têtes et la bibliothèque
  libarchive liés ;
- ajout de la notice de licence libarchive aux distributions binaires ;
- extension de `babet.archive.list()` avec détection par le contenu des archives
  TAR non compressées, tout en conservant miniz comme backend ZIP inchangé ;
- analyse progressive des métadonnées et données TAR avec libarchive, limites
  sur les entrées, tailles, somme des tailles, mémoire des chemins et détection
  des données tronquées ;
- ajout des champs canoniques `format` et `compression`, des types TAR, cibles
  de liens, métadonnées sparse et valeurs `nil` explicites pour les champs CRC
  et compression propres au ZIP ;
- ajout de l’extraction complète sécurisée des TAR non compressés, tout en
  conservant miniz comme backend d’extraction ZIP inchangé ;
- extraction TAR en deux passes : Babet inspecte l’archive épinglée en entier,
  valide chemins, limites, doublons, conflits et types de destination, puis
  relit le même descripteur et compare chaque en-tête avant préparation ;
- réutilisation pour TAR de la destination confinée par descripteurs, des
  temporaires `0600` dans le dossier final, écritures bornées, publication
  atomique fichier par fichier, nettoyage, workers et permissions sûres ;
- refus volontaire des fichiers TAR sparse, symlinks, hard links, FIFO,
  sockets, périphériques et types non pris en charge avant toute publication ;
- extension de `babet.archive.extractFile()` aux TAR non compressés avec
  sélection par nom brut exact, limites sur l’archive entière, seconde passe
  vérifiée, consommation en flux des données non sélectionnées et réutilisation
  de la destination confinée avec publication atomique ;
- possibilité de sélectionner un fichier régulier TAR sûr malgré des entrées
  non liées aux chemins dangereux, types spéciaux ou cartes sparse, tout en
  refusant un sparse sélectionné et toute donnée malformée dans l’archive ;
- extension de `babet.archive.create()` à la création déterministe de TAR non
  compressés avec le writer POSIX pax restreint de libarchive, tout en gardant
  miniz comme writer ZIP inchangé ;
- déduction du format TAR depuis `.tar`, ajout de l’option stricte
  `format = "zip" | "tar"`, conservation du ZIP comme repli compatible pour les
  autres extensions et, à ce stade, refus explicite des suffixes TAR compressés ;
- lecture en flux des fichiers source depuis des descripteurs épinglés, contrôle
  de l’inode, taille, mtime et ctime avant et après lecture, prise en charge des
  chemins pax longs, répertoires vides, workers, publication atomique de
  l’archive entière et métadonnées UID/GID/mode/date déterministes ;
- durcissement de `build_local.sh` par une empreinte du contenu de `src/` et
  de `CMakeLists.txt` ; lorsque des sources copiées depuis un ZIP conservent des
  dates anciennes trompeuses, Babet nettoie désormais uniquement ses propres
  objets CMake au lieu de réutiliser silencieusement un ancien code ;
- intégration statique reproductible de zlib 1.3.2, vérifiée par SHA-256,
  avec activation du seul filtre gzip interne de libarchive ;
- extension de `list()`, `extract()` et `extractFile()` aux TAR gzip détectés
  par le contenu, avec contrôle CRC/troncature du flux complet et les mêmes
  garanties de source épinglée, double passe, publication atomique, workers et
  refus des types spéciaux ;
- extension de `create()` avec déduction `.tar.gz`/`.tgz`, option stricte
  `format = "tar.gz"`, niveaux `0` à `9`, date gzip nulle en mode déterministe
  et sortie reproductible octet par octet ;
- application de `max_compression_ratio` aux TAR gzip sous forme d’un rapport
  global entre les octets annoncés des fichiers réguliers et la taille complète
  de l’archive compressée ;
- ajout d’un profil de build libarchive afin qu’un cache compilé sans les
  filtres gzip, xz, bzip2 ou zstd demandés soit automatiquement reconstruit lorsque la
  configuration des dépendances change ;
- intégration statique reproductible de XZ Utils/liblzma 5.8.3, vérifiée par
  SHA-256, avec utilisation forcée des en-têtes et de `liblzma.a` compilés
  localement plutôt que des versions de la distribution hôte ;
- extension de `list()`, `extract()` et `extractFile()` aux TAR xz détectés par
  le contenu, avec les mêmes garanties de validation du flux complet, source
  épinglée, double passe, publication atomique, workers et refus des types
  spéciaux ;
- extension de `create()` avec déduction `.tar.xz`/`.txz`, option stricte
  `format = "tar.xz"`, niveaux `0` à `9`, sortie déterministe et métadonnées de
  résultat explicites `format = "tar"` / `compression = "xz"` ;
- généralisation de `max_compression_ratio` aux TAR gzip, xz, bzip2 et zstd ;
- contrôle au démarrage de la cohérence entre les versions liblzma des
  en-têtes et de la bibliothèque liée, sur le même principe que zlib ;
- intégration statique reproductible de bzip2/libbz2 1.0.8 depuis la
  distribution officielle Sourceware, vérifiée par SHA-256, avec utilisation
  forcée de `bzlib.h` et `libbz2.a` compilés localement ;
- activation du seul filtre bzip2 interne de libarchive et extension de
  `list()`, `extract()` et `extractFile()` aux TAR bzip2 détectés par le contenu,
  avec les mêmes garanties de source épinglée, double passe, publication
  atomique, workers, détection des corruptions, limite de ratio et refus des
  types spéciaux que gzip et xz ;
- extension de `create()` avec déduction `.tar.bz2`/`.tbz2`/`.tbz`, option
  stricte `format = "tar.bz2"`, niveaux `1` à `9`, sortie déterministe et
  métadonnées `format = "tar"` / `compression = "bzip2"` ;
- contrôle au démarrage que la version libbz2 liée commence bien par la version
  1.0.8 épinglée et injectée par CMake ;
- intégration statique reproductible de Zstandard/libzstd 1.5.7, vérifiée par
  SHA-256, avec utilisation forcée des en-têtes et de `libzstd.a` compilés
  localement dans libarchive comme dans Babet ;
- activation du seul filtre zstd interne de libarchive et extension de
  `list()`, `extract()` et `extractFile()` aux TAR zstd détectés par le contenu,
  avec validation complète des frames par libzstd, prise en charge des frames
  concaténées, refus des corruptions et données finales étrangères, limite de
  ratio globale, source épinglée, double passe, publication atomique et workers ;
- extension de `create()` avec déduction `.tar.zst`/`.tar.zstd`/`.tzst`, option
  stricte `format = "tar.zst"`, niveaux `0` à `19`, sortie déterministe et
  métadonnées `format = "tar"` / `compression = "zstd"` ;
- contournement du problème de callback d’écriture personnalisé de libarchive
  3.8.8 pour zstd en utilisant son chemin intégré `archive_write_open_fd()`,
  tout en conservant le descripteur temporaire épinglé et la publication
  atomique de l’archive complète par Babet ;
- contrôle au démarrage de l’égalité exacte entre les versions libzstd des
  en-têtes et de la bibliothèque liée ;
- audit de tous les usages de `std::regex`, qui confirme que seul
  `babet.find()` l’utilisait ;
- ajout des filtres bornés `glob`, `iglob`, `path_glob` et `path_iglob` à
  `babet.find()` ;
- implémentation du glob sûr sous forme d’automate dynamique non récursif avec
  `*`, `**`, `?`, échappement par antislash, limite de 4096 octets, correspondance
  ancrée sur la chaîne entière, casse ASCII pour les variantes insensibles et
  absence de backtracking catastrophique ;
- remplacement de la dernière implémentation `std::regex` derrière `name`,
  `iname` et `path` par RE2 2025-11-05 et Abseil 20250814.2 liés statiquement,
  téléchargés et vérifiés par SHA-256 dans `build_local.sh` plutôt que pris sur
  le système hôte ;
- conservation des correspondances complètes de `name`/`iname` et de la
  recherche partielle de `path`, avec documentation des différences de syntaxe
  volontaires de RE2, notamment le refus des références arrière et des
  assertions d’anticipation ou de rétrospection ;
- limitation de chaque motif RE2 à 4096 octets et de chaque expression compilée
  à un budget mémoire de 1 Mio, en mode octets Latin-1 afin que les noms Linux
  non UTF-8 restent filtrables ;
- ajout de prédicats Lua partagés et sans allocation pour l’arité exacte ou
  bornée, les chaînes, nombres, entiers et booléens stricts, le `nil` facultatif
  et les chaînes sans octet NUL ;
- harmonisation des bindings publics autour de ces validateurs, suppression des
  conversions accidentelles nombre vers chaîne, refus des arguments en trop
  lorsque la signature documentée est fixe et conservation des chemins
  d’erreur sans `longjmp` pendant la vie d’objets C++ ;
- renforcement des tests de validation de `find`, des listings et itérateurs,
  copies d’arbres, `exec`, signaux, workers et options d’archives ;
- correction du paquet de release afin d’inclure le README français existant
  (`README.fr.md`) sous son véritable nom ;
- achèvement de l’audit final code/tests/documentation, synchronisation des
  références française et anglaise, correction de l’exemple d’échappement RE2
  et régénération des deux manuels PDF pour la 2.6.0 ;
- ajout de fixtures TAR déterministes en Lua pur pour les préfixes ustar, noms
  longs GNU, chemins pax, liens, fichiers sparse, types spéciaux, chemins
  dangereux, limites,
  corruptions, troncatures, archives concaténées, données finales étrangères,
  sources symlinkées, contenus extraits, permissions, écrasement, attaques par
  symlink de destination, nettoyage, sélection d’un seul fichier, archives
  mixtes et concaténées, politique sparse et workers.

La création, l’inspection et l’extraction ZIP continuent d’utiliser miniz avec
leurs contrats 2.5.0. La création, l’inspection, l’extraction complète et
l’extraction d’un fichier des TAR bruts, gzip, xz, bzip2 ou zstd utilisent
libarchive avec zlib, XZ Utils/liblzma, libbz2 et libzstd statiques. Les flux
compressés autonomes restent une décision ultérieure séparée.

## [2.5.0] - 2026-07-15

### Résumé de la version

Babet 2.5.0 ajoute deux capacités majeures entièrement auditées, tout en
poursuivant le durcissement local commencé avec les séries 2.3 et 2.4 :

- des pipelines de processus synchrones et en streaming, sans shell, avec
  statut par étape, entrées-sorties bornées, nettoyage des groupes de
  processus, rollback du lancement et prise en charge de Lua `<close>` ;
- la création, l'inspection et l'extraction de ZIP sécurisés, avec sortie
  déterministe, traitement progressif, limites anti-bombe, confinement strict
  des chemins, détection des mutations de la source et publication atomique ;
- des opérations de système de fichiers épinglées par descripteur pour
  `setAttributes()`, `touch()` et `--create-exe`, supprimant les dernières
  courses destructrices sur les chemins trouvées pendant la revue finale.

Validation fonctionnelle finale de cette version :

- 2235 PASS / 0 FAIL en mode dossier ;
- 2222 PASS / 0 FAIL en mode embarqué ;
- 2222 PASS / 0 FAIL en mode embarqué via `PATH` ;
- 9/9 modes validés sous ASan + UBSan ;
- 9/9 modes validés de nouveau avec le build normal final.

La barrière de publication exécute en plus les tests TLS locaux et les smoke
tests réseau via `./run_tests.sh --release` avant la création du tag.

### Notes de migration et d'utilisation

- `babet.pipeline()` et `babet.spawnPipeline()` n'invoquent jamais de shell.
  Les commandes et arguments doivent être fournis sous forme de chaînes
  séparées.
- Le code global d'un pipeline est celui de la dernière étape. Il faut consulter
  `all_succeeded`, `failed_index` et `stages` lorsqu'un échec intermédiaire est
  important.
- Avec les API de processus et pipelines en streaming, stdout et stderr doivent
  être drainés pendant l'exécution lorsqu'un volume important est possible.
- `babet.archive.create()` est déterministe par défaut et refuse les symlinks et
  objets spéciaux dans la source. Les archives existantes exposent leurs noms
  comme des octets ZIP ; les nouveaux noms créés doivent être en UTF-8 valide.
- `touch()` refuse désormais un symlink final pendant au lieu de créer sa cible.
- `setAttributes()` exige des integers Lua stricts pour l'UID, le GID et le
  mode ; les chaînes numériques ne sont plus converties.
- Les expressions régulières ECMAScript passées à `babet.find()` ne doivent pas
  provenir directement d'une personne non fiable, car `std::regex` n'impose
  aucune limite de temps d'exécution.


### Durcissement des courses sur le système de fichiers

- `setAttributes()` épingle désormais la cible résolue une seule fois et
  applique `fstat`, `chown`, le `chmod` éventuel et le rollback au même inode,
  empêchant un remplacement du chemin de rediriger une phase privilégiée.
- Correction d’une fuite Lua/C++ liée à `longjmp` en validant le chemin, UID,
  GID et mode avant de construire la chaîne propriétaire du chemin ; ces
  arguments conservent désormais leurs types Lua stricts documentés, sans
  conversion des chaînes numériques.
- Réécriture de `touch()` autour d’un parent épinglé, de `O_PATH` et de la
  création atomique `O_CREAT|O_EXCL` : plus de course entre test d’existence
  et ouverture tronquante, aucun fichier apparu concurremment n’est vidé, et
  les symlinks finaux pendants sont refusés.
- Documentation du risque de backtracking catastrophique pour les motifs
  ECMAScript non fiables transmis à `babet.find`, et correction des exemples
  de mode de `setAttributes()` dans la documentation utilisateur.
- `--create-exe` supprime désormais immédiatement le nom de son ZIP créé par
  `mkstemp`, puis transmet l’inode encore ouvert à miniz et à la fusion via
  `/proc/self/fd` ; l’archive temporaire ne peut plus être remplacée entre sa
  création et sa réouverture. La fusion finale épingle aussi le dossier de
  sortie, emploie un nom temporaire interne court et publie avec `renameat()` :
  le remplacement d’un parent symlinké ne peut plus rediriger le résultat et
  les sorties valides proches de `NAME_MAX` restent utilisables.

### Archives ZIP sécurisées

- Ajout de `babet.archive.create()` pour créer progressivement un ZIP depuis un répertoire, avec ordre et dates déterministes, compression de 0 à 9, entrées répertoire explicites, analyse source bornée, détection des modifications et publication atomique de l’archive complète.
- La création refuse les composants et entrées symlinkés, les types de fichiers non pris en charge, une sortie dans l’arbre source, les parents de destination dangereux, les symlinks cibles et toute mutation inattendue d’un fichier source.
- Ajout de `babet.archive.list()` pour inspecter les métadonnées ZIP, les types
  d’entrées, les tailles, méthodes, CRC, permissions Unix et chemins sans
  extraire.
- Ajout de `babet.archive.extract()` et `babet.archive.extractFile()` avec
  décompression progressive, limites anti-bombe configurables, contrôle CRC,
  fichiers temporaires dans le dossier final et publication atomique fichier
  par fichier.
- Refus des chemins absolus, composants `.`/`..`, backslashes, préfixes de
  lecteur, doublons, conflits fichier/répertoire, symlinks ZIP, entrées
  chiffrées et types spéciaux.
- Parcours sécurisé de la destination par descripteurs avec `openat`,
  `fstatat`, `O_NOFOLLOW` et `AT_SYMLINK_NOFOLLOW`, y compris pour les parents
  et cibles déjà présents.
- Ajout de limites sur le nombre d’entrées, la taille par entrée, la taille
  totale, le rapport de compression et la mémoire cumulée des noms, ainsi que
  d’un plafond de 128 Mio sur les allocations internes du lecteur miniz, et de
  bornes fixes sur l’arbre de répertoires implicites produit par l’extraction.
- Mise à jour de miniz 3.1.1 vers 3.1.2 afin d’intégrer les correctifs amont de
  lecture du répertoire central et de décompression avant d’exposer l’analyse
  d’archives non fiables.
- Ajout de tests déterministes construisant les fixtures ZIP en Lua pur :
  données binaires, DEFLATE, permissions, corruption CRC, écrasement,
  nettoyage, traversées, symlinks, doublons, limites et arguments stricts.
- Audit final P2-C : ouverture unique des archives via un descripteur de fichier
  régulier afin de refuser les FIFO sans blocage, validation UTF-8 des noms
  produits par `create()`, contrôle explicite de la plage de dates ZIP 1980-2107
  en mode non déterministe et noms temporaires indépendants du basename final
  pour prendre en charge les sorties proches de `NAME_MAX`.

### Pipelines de processus

- Ajout de `babet.pipeline()` pour les pipelines synchrones sans shell, avec
  pipes directs entre étapes, stdin binaire, capture du stdout final, stderr
  séparé par étape, capture bornée, timeout global et statuts individuels.
- Ajout de `babet.spawnPipeline()` pour piloter progressivement le premier
  stdin, le stdout final et chaque stderr séparé.
- Ajout des méthodes `read_stdout`, `read_stderr` indexé, `write` partiel,
  `close_stdin` idempotent, `is_running`, `pids`, `wait`, `terminate`, `kill` et
  `close`, avec nettoyage par `__gc` et Lua `<close>`.
- Le code global reste celui de la dernière étape ; `all_succeeded`,
  `failed_index` et `stages` conservent les échecs et signaux intermédiaires.
- Chaque étape possède son propre groupe de processus. Les échecs de lancement,
  timeouts, arrêts explicites, fermetures et nettoyages GC arrêtent les étapes
  déjà créées et leurs descendants restés dans ces groupes. Lors d'une fin
  normale, les descendants laissés en arrière-plan sont également supprimés
  avant la récupération du leader, sans risque de cibler un PID recyclé.
- Mutualisation des pipelines synchrones et streaming sur un lanceur
  multi-processus commun dans `process_common`, avec validation avant `fork` et
  rollback borné d'un lancement partiel.
- Ajout de tests déterministes pour les E/S binaires et partielles, les gros
  volumes stdin/stdout/stderr, SIGPIPE, les échecs intermédiaires, les erreurs de
  lancement, les timeouts, l'idempotence, les groupes, le GC et Lua `<close>`.
- Audit final P1-C : validation stricte des deux API et de toutes les méthodes,
  test des timeouts pendant `chdir`/`exec`, rollback d'un lancement partiel et
  de ses descendants, nettoyage d'un enfant en arrière-plan après une fin
  normale, protection lorsque les descripteurs standards 0/1/2 sont fermés,
  contrôle croisé code/tests/documentations FR-EN/exemples/manuels PDF.

## [2.4.0] - 2026-07-14

### Résumé de la release

Babet 2.4.0 supprime trois limites pratiques de la série 2.3 sans affaiblir les
garanties de sécurité établies par l’audit précédent :

- les programmes externes peuvent désormais être pilotés progressivement avec
  `babet.spawn`, sans conserver tout stdin, stdout ou stderr en mémoire ;
- les réponses HTTP et HTTPS peuvent être téléchargées directement vers un
  fichier avec une destination bornée, atomique et protégée contre les symlinks ;
- SQLite dispose maintenant de statements préparés réutilisables, de BLOB
  explicites et de transactions assistées avec rollback automatique sur erreur
  Lua.

Les contrats existants de `babet.exec`, `babet.http.request`, `db:exec` et
`db:query` restent disponibles. Les nouvelles API sont additives ; le moteur de
processus partagé et les smoke tests de release ont néanmoins été refactorisés
puis entièrement revalidés.

Validation finale de cette version :

- 1810 PASS / 0 FAIL en mode dossier ;
- 1797 PASS / 0 FAIL en mode embarqué ;
- 1797 PASS / 0 FAIL en mode embarqué via le `PATH` ;
- 9/9 modes d’exécution validés sous ASan + UBSan ;
- 9/9 modes de nouveau validés avec le build normal final ;
- smoke tests réseau : 6 contrôles bloquants réussis, 0 échec et 2 sondes
  publiques en avertissement informatif.

### Notes de mise à niveau et d’utilisation

Babet 2.4.0 est principalement additif, mais les règles suivantes sont
importantes lors de l’adoption des nouvelles API :

- `process:wait()` ne draine ni stdout ni stderr. Un enfant produisant beaucoup
  de sortie peut se bloquer tant que les deux flux ne sont pas lus ; les scripts
  longs doivent donc les drainer pendant l’exécution.
- `process:write()` peut n’écrire qu’une partie de la chaîne fournie. Il faut
  reprendre à partir du nombre d’octets renvoyé ou appliquer le motif write-all
  documenté.
- `babet.http.download()` ne valide la destination qu’après une réponse finale
  2xx complète. Un statut non-2xx renvoie des métadonnées avec `saved=false` ;
  une erreur transport, TLS, timeout, taille ou disque renvoie `(nil, err)` et
  préserve une destination existante.
- Les destinations de téléchargement refusent `..` et les composants de dossier
  parents symlinkés. Un symlink exactement à la destination finale est remplacé
  comme inode ; sa cible n’est pas modifiée.
- `db:transaction()` committe tout retour normal du callback, y compris `nil` et
  `false`. Il faut utiliser `assert` ou lever explicitement une erreur lorsqu’une
  opération renvoyant `(nil, err)` doit provoquer un rollback.
- Une seule itération de requête préparée peut être active par statement. Un
  reset ou une nouvelle exécution invalide l’itération précédente.
- Les chaînes Lua ordinaires restent bindées comme SQLite TEXT. Utiliser
  `babet.sqlite.blob(data)` lorsque la classe de stockage doit être BLOB.

### Statements SQLite, BLOB explicites et transactions

- Ajout de `db:prepare(sql)` pour créer un statement mono-instruction
  réutilisable avec `exec`, `query` appelable, `reset`, `close` et `finalize`.
- Les statements préparés sont automatiquement réinitialisés et débarrassés de
  leurs bindings entre deux exécutions ; une itération interrompue peut être
  réinitialisée explicitement ou remplacée par l'exécution suivante.
- Ajout de `babet.sqlite.blob(data)` pour binder une chaîne Lua binary-safe avec
  la classe de stockage SQLite BLOB, sans modifier le bind TEXT historique des
  chaînes ordinaires.
- Ajout de `db:transaction(callback [, mode])` avec les modes deferred,
  immediate et exclusive, rollback automatique sur erreur Lua du callback et
  restitution de ses valeurs après un booléen de succès.
- Ajout de `db:in_transaction()` et de protections contre les helpers imbriqués,
  leur utilisation dans une transaction manuelle existante et la fermeture de
  la connexion depuis le callback.
- Conservation du cycle de vie `sqlite3_close_v2` : un statement préparé avant
  `db:close()` reste utilisable jusqu'à sa finalisation.
- Ajout de 66 contrôles de non-régression couvrant réutilisation, rebinding,
  reset après break, erreurs de step, classes BLOB/TEXT, modes de transaction,
  rollback, erreurs du callback, imbrication, transaction manuelle et handles
  fermés.

### Téléchargements HTTP vers fichier

- Ajout de `babet.http.download(url, destination [, opts])` pour télécharger une
  réponse GET directement sur disque sans garder le corps complet en mémoire.
- Ajout de `max_file_size`, limité par défaut à 8 Gio et exigeant un entier Lua
  strictement positif ; la limite porte sur les octets réellement livrés par le
  client HTTP.
- Le téléchargement passe par un temporaire exclusif dans le même dossier et ne
  remplace atomiquement le chemin final qu'après une réponse finale 2xx complète.
- Une destination existante est préservée après erreur DNS, TCP, TLS, timeout,
  taille, écriture disque, statut non-2xx ou redirection non suivie ; tout
  temporaire inachevé est supprimé.
- Durcissement du chemin : le parent doit exister, `..` et les composants parents
  symlinkés sont refusés, tandis qu'un symlink exactement à la destination est
  remplacé sans modifier sa cible.
- Ajout d'un résultat compact (`status`, `saved`, `bytes`, `path`, `headers`,
  `headers_multi`) sans champ `body` en mémoire.
- Ajout de tests locaux déterministes pour fichiers binaires et vides,
  remplacement, redirections, erreurs HTTP, limite de taille, erreurs de
  transport et protections contre les symlinks, ainsi qu'un smoke test bloquant
  de téléchargement HTTPS local.

### Processus en streaming

- Ajout de `babet.spawn(command [, args] [, opts])`, qui renvoie un userdata
  processus avec des pipes stdin, stdout et stderr non bloquants.
- Ajout des lectures progressives `read_stdout`/`read_stderr` et de l'écriture
  partielle `write`, binary-safe, avec les résultats typés `timeout`, `closed`
  et `interrupted`.
- Ajout de `wait` borné, `terminate`/`kill` sur le groupe de processus,
  `close` idempotent, nettoyage automatique par le ramasse-miettes, PID et
  vérification non bloquante de l'état.
- Ajout de `launch_timeout`, qui borne la phase `chdir` + `exec`.
- Refactorisation de `babet.exec` et `babet.spawn` autour du même moteur de
  lancement durci : pipes CLOEXEC, environnement construit dans le parent,
  groupe de processus, diagnostic de lancement et nettoyage borné.
- Ajout de tests de non-régression pour stdin binaire, gros flux stdout/stderr
  séparés, timeouts, environnement/cwd, cycle de vie et validations.

## [2.3.0] - 2026-07-14

### Résumé de la version

Babet 2.3.0 est un audit complet du code, des tests et de la documentation, et
non une petite version fonctionnelle. Chaque module public a été comparé à son
implémentation C++ ou Lua, aux modes dossier et embarqué, ainsi qu’aux manuels
français et anglais.

Cette version apporte ou finalise notamment :

- une documentation bilingue exhaustive avec sommaire interne sur chaque page ;
- le durcissement du système de fichiers et de la création d’exécutables ;
- des contrats d’arguments Lua plus stricts et plus prévisibles ;
- des opérations bornées pour les processus, sockets, TLS, HTTP, inotify et
  workers ;
- une couverture de non-régression considérablement étendue ;
- une validation pré-release en une commande avec ASan, UBSan, reconstruction
  normale et smoke tests réseau.

Validation finale de cette version :

- 1637 PASS / 0 FAIL en mode dossier ;
- 1624 PASS / 0 FAIL en mode embarqué ;
- 1624 PASS / 0 FAIL en mode embarqué via le `PATH` ;
- 9/9 modes validés sous ASan + UBSan ;
- 9/9 modes de nouveau validés avec le build normal final ;
- smoke tests réseau : 4 contrôles bloquants validés, 0 échec et 2 sondes
  externes en avertissement informatif.

### Migration et contrats désormais plus stricts

Ces changements peuvent révéler des erreurs dans les scripts qui reposaient sur
des conversions implicites ou des arguments ignorés :

- Les fonctions publiques auditées refusent désormais les arguments
  supplémentaires non documentés au lieu de les ignorer silencieusement.
- Les API documentées avec des chaînes exigent en général de vraies chaînes Lua.
  Les conversions implicites nombre vers chaîne ne sont plus acceptées par
  `json.decode`, `split`, les parseurs de temps, les arguments de processus,
  les comptes système, les hôtes socket/TLS et les points d’entrée similaires.
- Les options numériques exigent désormais de vrais nombres ou entiers Lua
  finis. Les chaînes numériques, NaN, infinis, flottants à la place d’entiers et
  valeurs hors limites sont refusés lorsque le contrat le prévoit.
- `babet.sleep` conserve bien les unités `s`, `ms`, `us` et `ns`. Seules les
  formes implicites telles que `babet.sleep("1", "ms")` ou une unité numérique
  sont refusées.
- La suppression est explicite : `remove` supprime un fichier régulier ou un
  symlink, `rmdir` un vrai dossier vide, et `rmdirAll` un vrai dossier de façon
  récursive.
- Après le premier `workers.spawn`, `chdir` et les modifications de
  l’environnement du processus sont refusés afin d’éviter les races entre
  threads.
- Argparse refuse désormais les déclarations ambiguës : `-h`/`--help` réservés,
  noms ou destinations en doublon, `choices` troué, tableau de tokens invalide,
  ou positionnel requis après un positionnel optionnel.
- `logging.set_output` exige une méthode `write` appelable et
  `logging.set_level` refuse les seuils numériques non finis.
- `inotify.add(..., { onlydir = ... })` exige un booléen strict ; la chaîne
  `"false"` n’est plus considérée comme vraie.
- Les clés de tables JSON hors des formes tableau/objet documentées sont
  refusées, notamment zéro, flottants, booléens et formes mixtes invalides.
- `toml.decode`, JSON, Time, Inotify, Logging, Tables et Strings appliquent
  maintenant leur arité documentée.
- `babet.time.iso` arrondit les timestamps négatifs fractionnaires vers la
  seconde précédente, ce qui rend le formatage avant l’époque cohérent.

### Runtime et création d’exécutables

- Publication atomique de `babet --create-exe` : un ancien exécutable reste
  intact si la génération échoue.
- Refus d’écraser le binaire en cours d’exécution, y compris via un symlink
  équivalent.
- Exclusion de l’exécutable de sortie de son propre ZIP, pour des reconstructions
  stables.
- Exclusion récursive des métadonnées `.git`, `.svn` et `.hg`.
- Limite de taille par fichier embarqué avec diagnostic clair.
- Durcissement de l’analyse du ZIP ajouté au binaire : bornes, offsets et
  archives malformées.
- Agrandissement dynamique du buffer de `/proc/self/exe` au lieu de tronquer les
  chemins longs.
- En mode fichier, `require` trouve les modules voisins, `arg` est cohérent et
  les scripts `#!babet` sans extension `.lua` sont acceptés.
- Erreurs claires pour chemin absent, dossier sans `main.lua` et `main.lua` qui
  est lui-même un dossier.
- Diagnostics utiles pour les erreurs Lua non textuelles, en mode normal comme
  embarqué.

### Système de fichiers, chemins, attributs et sommes de contrôle

- Rejet cohérent des octets NUL dans les chemins, modes, champs
  d’environnement, options regex et chaînes associées.
- Durcissement de `copyTree` et `moveTree` contre les destinations redirigées
  par symlink, les destinations internes à la source, les racines source
  symlinkées et les collisions pouvant écrire hors de l’arbre demandé.
- Ajout de helpers de destination sécurisée et préparation orientée rollback.
- Conservation et réécriture des liens absolus internes lors des copies ou
  déplacements, tout en préservant les liens externes et cassés.
- Amélioration de `moveTree` entre systèmes de fichiers et conservation de la
  source en cas d’échec ou de collision.
- Suppression des bits setuid, setgid et sticky sur les fichiers copiés, tout en
  conservant les permissions ordinaires.
- Le mode continuation de `copyTree` remonte désormais les avertissements au
  lieu d’ignorer silencieusement les entrées non supportées ou illisibles.
- Distinction stricte de `remove`, `rmdir` et `rmdirAll`, y compris pour
  symlinks, FIFO et liens cassés.
- Durcissement de `find` : profondeurs, types, durée de vie des regex, erreurs de
  parcours, pruning et appels concurrents.
- Nettoyage et remontée d’erreurs renforcés pour `FileIterator`.
- Les checksums refusent les fichiers non réguliers et ne renvoient jamais un
  faux digest après une erreur de lecture ; les symlinks vers un fichier
  régulier restent acceptés.
- Rollback de `setAttributes` lorsqu’une modification partielle a réussi avant
  une erreur ultérieure.

### Processus externes (`exec`)

- Validation stricte de la commande, des arguments, options, environnement,
  cwd, stdin, timeout et limite de sortie.
- Entrées/sorties binaires robustes pour les gros volumes, les fermetures
  précoces de pipes et `EPIPE`.
- Timeout couvrant toute la séquence, y compris la préparation enfant, `chdir`
  et `exec`.
- Arrêt et récupération de tout le groupe de processus lors d’un timeout afin
  qu’un petit-enfant ne maintienne pas les pipes ouverts.
- Conservation de la sortie produite avant timeout et indicateurs de troncature
  avec `max_output`.
- Code de sortie normalisé à `128 + signal` lors d’une terminaison par signal.
- Nettoyage renforcé après erreur de `poll` et test d’injection déterministe
  dans le build normal.
- Préparation des arguments et de l’environnement avant `fork` pour réduire le
  travail non sûr dans l’enfant d’un processus multithread.

### Signaux et workers

- Ensemble POSIX supporté, noms stricts, modification depuis le thread principal
  uniquement, ordre fixe de dispatch, callbacks sans argument et livraison
  différée documentés et testés.
- Préservation des handlers lors de plusieurs `exec` concurrents et suppression
  des races globales autour de `SIGPIPE`.
- Durcissement de la pile et des limites de profondeur pendant la
  sérialisation/désérialisation des workers.
- Meilleurs diagnostics pour les erreurs worker non textuelles et les
  exceptions internes.
- Arguments de spawn et messages limités aux formes JSON denses documentées.
- Capacités inbox/outbox bornées et validation stricte des timeouts.
- Contrat clarifié pour `poll`, le résultat consommable de `join`, la fermeture,
  le drainage et les états `closed`/`full`/`timeout`.
- Transmission explicite de messages `nil`, tout en refusant les valeurs Lua
  non supportées.
- Verrouillage définitif du cwd et de l’environnement après le premier worker.
- Tests étendus sur le parallélisme réel, les workers indépendants, les files,
  la fermeture, les délais et les chemins d’erreur.

### Sockets TCP

- Validation stricte des hôtes, ports, backlog, délais, tailles et compteurs.
- Timeouts par appel pour `accept`, `recv`, `recv_line` et `recv_all`, prioritaires
  sur le délai par défaut du socket.
- Limite de 16 Mio pour `recv` et limite configurable et bornée pour `recv_all`.
- Conservation des octets tamponnés après timeout de `recv_line` et lors d’un
  appel ultérieur à `recv` ou `recv_all`.
- Les erreurs de timeout ou de taille de `recv_all` sont récupérables sans
  exposer de corps partiel.
- Résultats typés homogènes : `timeout`, `closed` et `interrupted`.
- Connexion bloquante interruptible par les signaux Babet et connexion vers un
  backlog saturé correctement bornée.
- Opérations sur socket fermé ou d’écoute durcies et `close` idempotent.

### TLS

- Connexion TLS directe et STARTTLS sur un socket TCP existant.
- Vérification de la chaîne et du nom d’hôte activée par défaut, avec recherche
  du trust store système.
- SNI indépendant de la vérification, y compris pour les connexions de test en
  `verify=false`.
- Isolation de `ca_cert`/`ca_path` dans un `SSL_CTX` privé par connexion : une CA
  personnalisée ne fuit plus vers les connexions suivantes et ne crée plus de
  race entre workers.
- TLS 1.2 minimum par défaut et option pour exiger au moins TLS 1.3.
- Deadline globale du handshake et délais pour les entrées/sorties TLS.
- Refus de STARTTLS si du plaintext reste tamponné, sans perdre ces octets.
- Échec STARTTLS fail-closed après le début du handshake ; les erreurs de
  validation antérieures laissent le TCP utilisable.
- Validation stricte des hôtes, ports, options de vérification, CA, hostname,
  version, timeout et octets NUL.

### HTTP

- Alignement complet des URL, méthodes, headers, query, corps, TLS,
  redirections, timeout et limites avec l’implémentation.
- Validation stricte de l’autorité et du host, rejet CR/LF, noms de headers
  validés et query limitée aux scalaires.
- Normalisation de la query, encodage UTF-8, fusion avec une query existante et
  suppression du fragment documentés et testés.
- Corps de requête et réponses binaires.
- `headers_multi` pour les headers répétés, avec conservation du mapping simple
  `headers`.
- `max_body_size` borné et rejet d’une réponse trop grande sans corps partiel.
- Timeout global couvrant connexion, TLS, envoi et réception.
- Contrat clarifié pour redirections, casse des méthodes, HEAD et surcharge des
  différentes formes de POST.

### SQLite

- Suppression de la documentation d’une API inexistante
  `prepare`/`step`/`finalize`, remplacée par le vrai contrat
  `open`/`exec`/`query` et itérateur.
- Distinction entre `exec(sql)` multi-instructions et la forme paramétrée limitée
  à une instruction.
- Correction du SQL vide ou composé seulement de commentaires avec paramètres :
  aucun statement SQLite nul n’est désormais déréférencé.
- Les chaînes Lua sont bindées comme TEXT ; les BLOB lus depuis SQLite restent
  des chaînes Lua binaires.
- Documentation des binds positionnels/nommés, placeholders, colonnes en
  doublon, `NULL`, TEXT/BLOB vides, DML paresseux et durée de vie d’un itérateur
  après `db:close`.
- Options strictes, rejet des NUL SQL, busy timeout borné, nettoyage des
  itérateurs et erreurs sur `step` couverts par les tests.

### JSON

- `json.decode` exige une vraie chaîne Lua et `json.encode` applique son arité.
- Correction des tables ne contenant que des clés invalides : elles échouent au
  lieu d’être encodées en `{}`.
- Documentation exacte des formes tableau/objet, du `nil` racine, de
  `json.null`, des tableaux vides, doublons, UTF-8, NUL binaires, grands entiers,
  cycles, indentation et profondeur.
- `as_array` remplace la métatable ; un ancien tableau décodé non vide puis vidé
  doit être marqué de nouveau pour redevenir `[]`.

### TOML

- `toml.decode` exige exactement une vraie chaîne Lua.
- Conservation des clés TOML citées contenant `\u0000` grâce à une insertion
  Lua tenant compte de la longueur au lieu d’une API de chaîne C.
- Documentation des entiers signés 64 bits, bases, infinis, NaN, Unicode, clés
  citées, dotted keys, arrays hétérogènes, dates/heures, conteneurs vides et
  informations perdues lors de la conversion Lua.

### Inotify

- Arités strictes pour le watcher et ses méthodes.
- `opts.onlydir` exige un booléen strict.
- Documentation des watches fichier/dossier, du remplacement de masque, des
  lectures par lots, événements `ignored`, `unmount`, overflow, interruption par
  signal, watches multiples et instances multiples.
- Correction d’une fuite détectée par LeakSanitizer : un longjmp Lua évitait le
  destructeur d’une `std::string` vivante dans un chemin d’erreur d’argument.

### Temps et sommeil

- Suppression des conversions implicites chaîne/nombre dans Sleep, ISO et les
  durées.
- Conservation inchangée des unités `s`, `ms`, `us` et `ns`.
- Arrondi cohérent vers le bas des timestamps négatifs fractionnaires.
- Documentation des horloges temps réel/monotone, de la grammaire ISO exacte,
  des offsets, années avant/après l’époque, durées non normalisées, forme
  canonique et contrats d’erreur.

### Argparse

- Métadonnée renommée de LuaPilot vers Babet et version du module portée à
  1.1.0.
- Arités strictes et validation complète des champs d’options.
- Rejet des noms/destinations réservés, malformés, dupliqués ou ambigus.
- Construction atomique : une erreur interceptée avec `pcall` ne laisse aucune
  option ni aucun alias partiellement enregistré.
- Ordre strict des positionnels et tableau explicite de tokens dense.
- Conservation des comportements utiles : valeurs inline, valeurs négatives,
  options répétées (dernière valeur gagnante), tokens ressemblant à des options
  et `--`.
- Clarification : les valeurs par défaut ne passent ni par `choices` ni par
  `convert`.

### Chaînes et tables

- `split` exige de vraies chaînes Lua tout en conservant données binaires, NUL,
  séparateur littéral d’un octet, champs vides et mode par octets.
- Documentation complète de `mergeTables` : ordre, compaction, dernier écrivain
  gagnant, références superficielles, parcours brut et métatables ignorées.
- Documentation complète de `deepCopyTable` : cycles, valeurs partagées, entrées
  brutes, clés tables non copiées, métatables partagées et limite de 75 niveaux.
- Correction d’un cycle se refermant exactement à la profondeur maximale : la
  copie existante est réutilisée avant de refuser une nouvelle table réellement
  plus profonde.

### Logging

- Métadonnée renommée de LuaPilot vers Babet et version du module portée à
  1.1.0.
- Protection de toute la chaîne de log : `tostring`, horodatage et écriture du
  sink ne peuvent plus faire remonter une erreur.
- `set_output` vérifie une méthode `write` appelable, y compris via `__index`.
- Arités strictes et rejet des seuils non finis, tout en conservant les niveaux
  numériques personnalisés finis.
- Documentation des heures locales, messages multilignes/binaires, couleurs,
  état partagé dans un état Lua, isolation des workers et absence de niveau
  `fatal`.

### Documentation et validation

- Réécriture des manuels FR/EN face au code et aux tests pour tous les modules :
  FS, SYS, USER, EXEC, SIGNAL, WORKERS, SOCKET, TLS, HTTP, SQLite, JSON, TOML,
  Inotify, Time, Argparse, Strings, Tables et Logging.
- Index descriptifs et sommaire interne stable sur chaque page de module.
- Régénération des PDF complets avec liens internes fonctionnels.
- Harnais porté à 1637 contrôles en mode dossier et 1624 dans chacun des modes
  embarqués.
- Ajout de `./run_tests.sh --release` : ASan + UBSan, restauration et validation
  du build normal, puis smoke tests réseau sur le binaire final.
- Sondes bloquantes sur le contrat Babet et sondes Google/AUR informatives ;
  `BABET_SMOKE_STRICT_EXTERNAL=1` les rend bloquantes.

### Limites connues conservées

- Babet reste ciblé Linux/glibc ; aucune portabilité macOS/BSD n’est annoncée.
- `exec` utilise encore `execvpe` de glibc ; résoudre complètement le PATH dans
  le parent puis utiliser seulement `execve` reste un hardening supplémentaire
  possible.
- Les channels worker-à-worker et l’arrêt forcé d’un thread ne sont pas fournis :
  les échanges passent par le parent et la fermeture exige la coopération du
  worker.
- Les helpers Lua ZIP/TAR ne font pas encore partie de l’API publique.
- Valgrind est facultatif ; ASan et UBSan sont les validations mémoire et
  comportement indéfini principales de la release.

### Lot 9 — prototype FLTK séparé

- Ajout d'un minuscule hôte compagnon optionnel FLTK 1.4.5 consommant le SDK
  autonome `libbabet` ; le CLI/build Babet normal reste totalement sans GUI.
- Le prototype à un bouton exerce FLTK -> Lua via le chemin scalaire existant
  `babet_context_call_global()`, contient volontairement une erreur de callback
  Lua sans sortir de la boucle FLTK, puis vérifie la récupération au callback
  suivant.
- Ajout d'un ordre explicite callbacks/destruction, d'un auto-test GUI utilisable
  en headless, d'un bootstrap FLTK optionnel épinglé, de mesures taille/`ldd` et
  de la liste des capacités Lua -> hôte manquantes qui définira le Lot 10.
- Validation mainteneur verte : la campagne normale reste à 9/9 modes OK et
  l'auto-test FLTK récupère après l'erreur volontaire de callback. Le prototype
  strippé mesure 15 288 072 octets avec FLTK statique et la fermeture dynamique
  X11/runtime système attendue.
- La validation FLTK séparée publie désormais atomiquement son journal complet
  dans `babet-fltk-tests.txt`, y compris en cas d'échec, sans toucher à
  `babet-tests.txt`.
- La validation mainteneur finale du 25/08/2026 confirme la bonne publication du journal FLTK dédié et maintient le prototype au vert : récupération après erreur de callback Lua, désactivation des callbacks avant destruction, absence de `libfltk.so` dynamique et aucune dépendance GUI ajoutée au CLI Babet normal.
