# Status — esphome-projects
> MàJ : 2026-12-22

**Linky : capteur « Puissance Active » (2026-12-22, flashé en OTA à 20 h 48, ESPHome 2026.11.2)** :
puissance réelle tirée du réseau, calculée dans le boîtier à partir de l'index EAST (Wh entiers, lu en
texte) — `packages/linky_active_power.h`. Pas entre deux pas de l'index espacés d'au moins 60 s,
plafonné à 1 Wh / temps sans bouger (marge 3 s), 0 quand « Injection en cours » est allumé, médiane
sur 3. Simulé (trame / 1,25 s, une lecture sur deux perdue, 1–10 % abîmées) : ±50 W de 10 W à 8 kW,
~70 s pour se caler entre 400 et 600 W. Premier relevé réel : 2 552 W pour 2 896 VA. Compteurs
(acceptées, rejetées, redémarrages) dans le journal toutes les 10 min.
- [ ] Comparer avec le Linky et la SolarFlow au premier midi ensoleillé (près de l'équilibre).

**Linky : capteur « Injection en cours » (2026-12-22, flashé en OTA, ESPHome 2026.11.2)** : bit 9 du
registre d'état STGE (sens de l'énergie active, 1 = on renvoie au réseau ; Enedis-NOI-CPT_54E v3,
p. 24). Publié seulement quand deux lectures de suite concordent ; le registre brut est journalisé
à chaque changement. Motif : le jour rouge du 22/12, la puissance apparente est restée à 0 pendant
~4 h avec la SolarFlow à 400–670 W, et elle bascule ~640 VA ↔ 0 autour de l'équilibre (réactif),
donc elle ne dit pas si l'on injecte. Suivi côté HA : régulation de la sortie SolarFlow à décider.
- [ ] Vérifier au premier midi ensoleillé que le capteur s'allume quand la puissance apparente
  tombe à 0 (compteur en mode consommateur : bit non encore vu à 1).

**Guirlande salle à manger `dining-garland` (2026-12-19, flashée en ESPHome 2026.11.2)** : nouvelle
guirlande de 50 LED SK6812, ordre GRB comme la veilleuse cristal, sur l'ancien banc de test des motifs
(D1 mini Pro, 16 Mo de flash, broche D1). Même comportement que le sapin et les guirlandes du jardin
(`packages/smartiot_led.yaml`). Nombre de LED compté sur la guirlande (blocs de 10 de couleur).
Trouvé en passant : après un effet « Color Twinkles », une couleur unie ou l'extinction n'étaient
jamais appliquées, la guirlande gardait la dernière image. Bug d'esphome-addressable-effects, corrigé
sur sa branche locale `fix/color-twinkles-stop`, non publiée. La guirlande tourne avec cette version
locale ; un build depuis GitHub reprendrait l'ancienne tant que la correction n'est pas publiée.
Posée devant un fond bleu : son autoPlay se limite aux effets sans bleu, violet ni rouge une fois la
correction gamma appliquée (TwinkleFox Fairy, Forest, Snow) plus une bougie orange (« Orange Candles »,
les flammes du sapin dans un orange qui s'affiche orange) ; la liste d'autoPlay du paquet devient
une substitution (`autoplay_effects`), inchangée pour le sapin et le jardin.
Les effets TwinkleFox des guirlandes n'ont plus le « refroidissement incandescent » : un scintillement
blanc finissait sur un petit éclat rouge (paquet commun : sapin et jardin compris).
- [ ] Publier la correction de la bibliothèque, puis reflasher les appareils qui ont les effets
  Color Twinkles : sapin, guirlandes du jardin, veilleuse cristal, lit parental, teddy.
- [ ] Reflasher le sapin et les guirlandes du jardin (en journée) pour la fin de scintillement sans rouge.
- [ ] Micro probable sur A0 (valeurs qui bougent sans arrêt, à côté d'une enceinte) : décider s'il
  doit servir.
- [ ] Wi-Fi : au premier démarrage, la borne la plus proche l'a refusée deux fois ; -66 dBm en place.

**Mode Météo des horloges (2026-12-13, flashé sur les deux horloges en ESPHome 2026.11.2)** : horloges à LED (Émilie, bibliothèque de
Timothée) — une icône animée par état météo de HA, dessinée en code (`packages/matrix_weather.h`)
au lieu des images : les 15 états, dont les 6 qui laissaient la gauche vide (neige, pluie et neige,
brouillard, grêle, vent, vent et nuages) ; pluie, neige et grêle qui tombent, éclair qui frappe,
rayons du soleil qui scintillent, nuages qui dérivent, brouillard qui glisse, étoiles qui
scintillent ; « ? » quand HA ne donne pas d'état. Lune au lieu du soleil une fois le soleil couché
(`sun.sun` de HA, non vérifiée d'ici : absente → icônes de jour). Version nuit tout en rouge sous
50 % de luminosité, comme les décors. Température arrondie au degré, centrée, « --° » sans donnée
(avant : « nan° », « ° » coupé sous -10 °C, espace en tête de 0 à 9). Bloc `image:` au nouveau
format (l'ancien disparaît en ESPHome 2027.1) et `rgb_order` → `channel_colors` (2027.3) ; les 9
images météo, devenues inutiles, supprimées. Banc natif : rendus jour/nuit, 10 min par état sous
sanitizers ; les deux horloges compilent (ESPHome 2026.11.2), sans plus aucun avertissement de
dépréciation.
- [ ] Juger de visu en mode Météo : couleurs justes (ordre des couleurs passé à `channel_colors`),
  lisibilité des icônes derrière le PVC, lune le soir derrière un nuage (`sun.sun`).

**Mode Réveillon des horloges (2026-12-13, flashé sur les deux horloges en ESPHome 2026.11.2)** : horloges à LED (Émilie, bibliothèque de
Timothée) — l'option « Reveillon » du sélecteur Ambiance existait, mais l'horloge gardait son icône
normale. Décor ajouté (`packages/matrix_reveillon.h`) : coupe de champagne à la place de l'icône,
bulles qui montent et éclatent dans la mousse, reflet qui glisse sur le verre ; traversent l'heure :
trois fusées de feu d'artifice, une pluie de confettis, une bouteille qui fait sauter son bouchon,
l'année qui vient (« 2027 » : calculée par l'horloge, l'année suivante en décembre, l'année en cours
ensuite ; pas d'heure valide → ce passage est sauté), et la coupe elle-même qui part trinquer avec
une autre au milieu de l'heure. Version nuit tout en rouge comme les autres décors. Pas de moment
minuit (choix de l'utilisateur : les enfants ne sont pas dans leur chambre à minuit). Banc natif :
rendus jour/nuit, 2 h simulées sous sanitizers sans erreur ; les deux horloges compilent (ESPHome
2026.11.2).
- [ ] Juger de visu derrière le PVC, ambiance « Reveillon » + mode Horloge (verre gris-bleu,
  bouchon marron).

**Bouilloire `smart-kettle-kitchen` : erreurs à répétition (2026-12-09, v0.9.1 flashée en ESPHome
2026.11.2)** : diagnostic sur l'historique HA — chaque passage en « Error » tombe sur un saut de la
sonde (93 → 73 → 93 °C en une seconde, bouilloire posée, chauffe coupée), que la sécurité « plus de
10 °C par seconde » ou le test de sonde avant chauffe prend, à juste titre, pour une sonde en panne.
Sauts rares le 29/11, fréquents depuis le 2/12, surtout après une ébullition : mauvais contact
supposé (connecteur bouilloire/socle, ou sonde dans le fond). Firmware corrigé au passage : motif de
l'erreur publié dans HA (« Kettle Fault », avec les valeurs en cause) ; maintien au chaud → ébullition
referme le relais (avant : aucune chauffe, puis erreur) ; garde « plus de lecture de la sonde depuis
5 s » sur son propre minuteur (avant : jamais déclenchée). Seuil de 10 °C/s inchangé.
- [ ] Test en cours (utilisateur) : autre bouilloire sur le même socle. Sauts persistants → socle
  (connecteur, carte) ; disparus → bouilloire d'origine (sonde ou son connecteur).

**Motifs du sapin (2026-12-06, flashé)** : sept motifs propres au sapin, dessinés du pied (LED 0,
côté contrôleur) à la cime, ajoutés à sa lecture automatique : sucre d'orge, ampoules rétro en
chenillard, bougies, boules de Noël, comète, neige qui tombe et s'accumule au pied, remplissage
couleur par couleur (`packages/christmas_tree_effects.h`). Alimentation du sapin inconnue : ces
motifs, qui allument presque toute la guirlande, se limitent à ~3 A estimés. Testés un par un sur
le sapin sans redémarrage ; rendu à juger de visu.
- [ ] Juger les motifs de visu (vitesses, couleurs) ; baisser `MAX_MA` si le sapin redémarre.

**Sapin du salon `christmas-tree` (2026-12-06, flashé et adopté dans HA)** : passage du vieux firmware SmartIot `led_RGB-d1`
v2.6.1 à ESPHome 2026.11.2 par la mise à jour MQTT de SmartIot. D1 mini, 200 WS2812 sur D1, ordre
RGB : son binaire est celui de `led-d1` (ourson, D1 prouvé) à l'ordre des couleurs près (comparaison
mot à mot). Même comportement que les guirlandes (anciens motifs, autoPlay toutes les 45 s, reprise
du dernier effet à l'allumage), désormais partagé dans `packages/smartiot_led.yaml` ; `xmas-light.yaml`
réécrit dessus, config résolue identique (pas de reflash). État gardé en flash : il se rallume au
branchement s'il était allumé, comme l'ancien.
- [ ] Voir une soirée entière : bit-bang sur D1, repli `loop_interval: 33ms` si le Wi-Fi décroche.

**Guirlandes du jardin `xmas-light` (2026-12-04, flashé et adopté dans HA)** : passées du vieux
firmware SmartIot `xmas_light-sonoffsv` v2.6.0 (Sonoff SV, 1 Mo de flash) à ESPHome 2026.11.2 par la mise
à jour MQTT de SmartIot, avec tous ses motifs. Source perdue : broche GPIO4, puce WS2812 et ordre RGB
lus dans la boucle d'envoi du binaire ; 200 LED ; relais GPIO12 gardé en interrupteur à part. Motifs
manquants ajoutés au module `esphome-addressable-effects` (Confetti, Pride, Sinelon, 5 palettes,
paillettes). Allumée sans motif précisé, elle reprend le dernier, `autoPlay` après un redémarrage :
fait dans la config, car HA envoie toujours un mode de couleur à l'allumage et `resume_effect`
d'ESPHome ne s'applique alors jamais (vu au premier essai : allumée en blanc). Entités HA inchangées :
`light.guirlandes_noel`, `switch.guirlandes_noel_switch`. Essai de 4 min sous `autoPlay` la nuit
du 3 au 4 : Wi-Fi tenu (-36 dBm, aucune coupure de l'API).
- [ ] Voir sur une soirée entière que le Wi-Fi tient (envoi en bit-bang, interruptions coupées 6 ms
  par image) ; sinon `loop_interval: 33ms`.

**Veilleuse ourson de Timothée `teddy-light` (2026-12-01, flashé et adopté dans HA)** : passée du
vieux firmware SmartIot `led-d1` v2.6.1 à ESPHome 2026.11.1, à distance (prise inaccessible) par la
mise à jour MQTT de SmartIot, publiée depuis le Mac (paho du `.venv`). Broche D1 confirmée (même
binaire que l'ex-`master-bed-light`, devenu `parent-bed-light` sur D1, même MAC) ; place OK (ancien
découpage flash à 2 Mo de programme, image de 451 Kio). Effet `autoPlay` refait sur l'appareil : un
effet au hasard toutes les 45 s, comme l'ancien. Entité HA : `light.veilleuse_timothee` (inchangée).
- [ ] Vérifier de visu que l'ourson s'allume (broche, ordre des couleurs) au prochain allumage.

**Mesures ralenties vers HA (2026-11-29, NON flashé)** : 82 % de la base d'historique de HA venait
de modules qui publiaient tension, puissance et courant chaque seconde (sauvegarde HA au-dessus
de la limite HA Cloud). Tension, fréquence, RSSI → moyenne par minute ; puissances, énergies,
courant de la filtration → une valeur par minute ou tout de suite sur un vrai changement ;
coordonnées du radar TV → 10 s. Ce que le module lit lui-même (intégration d'énergie, puits,
filtration, sonde de la bouilloire) reste brut en interne, HA reçoit une copie du même nom
(même entité, historique continu). Packages : Shelly Plus 2PM, 2PM Gen3, Pro 1PM, Pro 2PM,
1PM Gen4, Nous A5T, A1T, LD2450 ; appareils : bouilloire, relais BLE du garage, PAC piscine,
prise onduleur (seuil 20 W). 30 configs validées, compilation testée sur un ESP32 et un ESP8266.
- [ ] Flasher les 30 appareils (effet au flash de chacun ; rien ne change avant). Fait : bouilloire
  (2026-12-09, avec son correctif).

**Décors de nuit (2026-11-20, flashé sur les deux horloges en ESPHome 2026.11.0)** : horloges à LED — sous 50 % de
luminosité (coucher), les quatre thèmes restent affichés au lieu de l'horloge nue, en version nuit
tout en un seul rouge (`matrix_decor::to_night()`) : à 22 %, ESPHome allume chaque LED au niveau 1
(en 2026.10 toute couleur vire au blanc ou au jaune ; en 2026.11 elle garde sa teinte dominante,
mais sans nuance), donc les détails sont faits de LED éteintes. Icônes de nuit : citrouille
au visage en creux, sapin à guirlande en trous, Hedwige aux yeux creusés (pupilles allumées),
Pikachu inchangé ; les personnages passent cernés de LED éteintes. Au-dessus de 50 %, rendu
identique au pixel près (banc natif, 20 min par thème). Flashé avec ESPHome 2026.11.0 (sorti le
2026-11-18), désormais celui du `.venv` du repo (il était resté en 2026.7.4) ; le code compile aussi
en 2026.10.0. Ce flash a aussi livré Harry Potter à l'horloge de Timothée. À juger sur l'horloge,
de nuit.

**Thème Harry Potter (2026-11-19, flashé sur l'horloge d'Émilie, puis le 2026-11-20 sur celle de Timothée)** : horloges à LED — option
« Harry Potter » du sélecteur Ambiance, choisie à la main depuis HA comme Pokémon (la prochaine
bascule de l'ambiance maison l'écrase). Pensé pour l'horloge d'Émilie, présent sur les deux comme
Pokémon. Hedwige perchée à la place de l'icône (cligne des yeux, jette un œil à l'heure), et
traversent l'heure : Hedwige elle-même qui s'envole porter une lettre puis revient se poser, le
Poudlard Express et sa fumée, le Patronus (cerf argenté cerné de LED éteintes : en bleu, il se
confondait avec l'heure bleue), une volée de grandes lettres de Poudlard (rabat et
cachet rouge), la plume de Wingardium Leviosa, Harry sur son balai qui poursuit le vif d'or
(`packages/matrix_harry_potter.h`). Icône et lettres choisies sur rendus « derrière le PVC ».
Les deux horloges compilent (ESPHome 2026.10.0). À juger sur l'horloge : les cheveux de Harry
(marron foncé, peut se fondre derrière le PVC). Ce flash a aussi livré Noël et Pokémon à l'horloge
d'Émilie : les deux horloges ont désormais les mêmes décors, Harry Potter en plus chez Émilie.

**Thème Pokémon (2026-11-18, flashé sur l'horloge de Timothée, puis le 2026-11-19 sur celle d'Émilie)** : horloges à LED — option « Pokémon »
du sélecteur Ambiance, choisie à la main depuis HA (pas d'ambiance maison correspondante : la prochaine
bascule de l'ambiance maison l'écrase). Tête de Pikachu qui cligne et crépite, et Pikachu, Poké Ball,
Tonnerre, Salamèche, Rondoudou, Magicarpe qui traversent l'heure (`packages/matrix_pokemon.h`).
Les deux horloges compilent (ESPHome 2026.10.0, celui de `esphome-dashboard/.venv` : le `.venv` du
repo est resté en 2026.7.4, en retard sur la flotte). Pointes d'oreilles en marron **à juger sur
l'horloge** (derrière le PVC blanc, le marron peut se fondre : repli = jaune). À venir : un bouton
pour que Timothée choisisse le thème lui-même. Ce flash a aussi livré le décor de Noël à l'horloge de Timothée
(elle tournait encore sur le firmware Halloween du 2026-10-28).

**Mode Noël (2026-11-04, décor flashé sur les deux horloges avec Pokémon puis Harry Potter)** : horloges à LED — sapin et personnages de Noël
(`packages/matrix_christmas.h`) ; la mécanique commune avec Halloween vit dans `packages/matrix_decor.h`
(Halloween rend les mêmes images qu'avant, vérifié sur 10 min par un banc natif). Tablettes : clic de Noël
(`sounds/tx_ultimate/christmas/clic.flac`) quand l'ambiance est « Noël » ; le décor vient d'`esphome-dashboard`.

**Mode Halloween des TX Ultimate (2026-10-25)** : pack sonore `sounds/tx_ultimate/halloween/`
(os OGA CC0, chaînes Eneria, fantôme ElevenLabs, tonnerre « Thunder Strike » de tanweraman —
provenance et traitements dans son README ; outils `sounds/tx_ultimate/tools/`, dont
`match_level.py`). Va avec `esphome-tx-ultimate` v2.3.0 (flash 8 Mo) et `esphome-addressable-effects`.
**Flotte TX passée en 8 Mo en OTA** (bootloader + table, NVS conservée à 0x9000) : les 12 le 25/10,
puis toutes reflashées depuis leurs configs de production (sons publiés, tonnerre +5 dB). Toutes en
thème Default. Reste : Wi-Fi dégradé du dressing (latence ~1,7 s, cause inconnue).

**Voice PE en mode « remote » (wake word côté HA) : cercle LED bloqué sur « réponse » après
chaque échange — corrigé dans `packages/home-assistant-voice_local-remote.yaml` (2026-10-08),
À FLASHER** sur ha-voice-office / -kitchen / -garage2. Cause : `on_end` attendait
`not voice_assistant.is_running`, qui vaut `is_running() || is_continuous()` → jamais faux en
flux continu (média aussi laissé à -20 dB). Nettoyage déplacé dans un script `end_conversation`,
lancé par `on_idle` en remote. Config validée (ESPHome 2026.9.1), **pas compilé**.

**salon-ble-relay : carte Olimex ESP32-POE-ISO morte, remplacée (2026-08-11).** Autopsie :
offline depuis le matin, USB énumère (CH340 OK) mais ESP32 muet jusque dans sa ROM (esptool
sans réponse malgré l'auto-reset natif) → module HS. Carte neuve (ESP32-D0WD-V3 rev 3.1,
MAC `d8:bc:38:f7:9a:88`) flashée en série, YAML inchangé. Dette optionnelle relevée par le
boot log : `minimum_chip_revision: "3.1"` + `sram1_as_iram: true` (+40 Ko d'IRAM, utile à
un proxy BLE) — à poser lors d'un prochain OTA.

**Linky : barème Tempo du 1ᵉʳ août 2026 flashé en OTA (fait le 2026-08-11)** — le
compteur valorise au nouveau barème (`dff16b0`, six substitutions).

**esp-heishamon en mode actif (2026-08-10)** : l'ESP (carte HeishaMon ESP32) est seul maître
sur le CN-CNT — `listen_only: false` + `tx_enable_pin: GPIO5`. Détails et suivi dans le
`status.md` du repo `esphome-heishamon`.

---

**Volet roulant cuisine / Shelly Plus 2PM (nouveau chantier) :** archi arrêtée — hardware
dans `packages/shelly-plus-2-pm.yaml`, mouvement en YAML natif (`cover.current_based`),
intelligence solaire dans un composant externe dédié `sun_cover` (repo à créer).
`kitchen-shutter.yaml` est en **étape 1 / calibration** : flashé en OTA le 2026-07-25
(ESPHome 2026.7.2), device nommé et câblé pour de bon, mais les relais restent exposés
bruts le temps de mesurer le mapping relais/entrées, les durées de course et les seuils
de courant. Il tournait jusqu'ici sous le firmware `pool-filtering-relay` (config Shelly
**Pro** : SPI sur la bobine du relais 1) et squattait son nom DNS — nom désormais libéré.

**Matériel confirmé par les logs (plus d'hypothèse) :** ESP32 rev3.1 **2 cœurs**, PCB
**v0.1.9** (ADE7953 trouvé en 0x38 sur SDA GPIO26 / SCL GPIO25, IRQ GPIO27). Les
substitutions par défaut du package sont donc les bonnes, aucune surcharge de broche.
Métrologie vivante : 234,5 V, ~0,018 A de plancher de bruit sur les deux canaux.

**Mapping mesuré le 2026-07-25 (plus d'hypothèse) :** bouton montée → entrée 1 (GPIO5)
→ relais 1 (GPIO13) → **canal A** ; bouton descente → entrée 2 (GPIO18) → relais 2
(GPIO12) → **canal B**. Câblage « naturel », aucune inversion. Moteur : **0,45 A / ~100 W**
en régime contre **0,018 A** de plancher de bruit → `moving_current_threshold: 0.2` tombe
au milieu. Les **deux** canaux comptent la puissance en négatif (`power_a/b_sign: -1`).
Le **STOP arme bien les deux entrées** simultanément (hypothèse centrale du composant,
validée) ; les appuis directionnels sont séparés de ~1 s, la signature est franche.
Impulsions de 230 à 600 ms.

⚠️ Les horodatages des logs API sont ceux de **réception client** et le WiFi du Shelly
livre en rafales (économie d'énergie) : inutilisables pour mesurer un écart fin entre
deux fronts. Mesurer l'écart des 2 entrées **on-device** (`millis()`) avant de figer la
fenêtre de détection du STOP.

**Calibration terminée le 2026-07-25.** Le courant **chute au plancher de bruit** en
butée (le moteur a ses propres fins de course internes qui coupent l'alimentation — ce
n'est pas un calage), ce qui est le cas nominal de `current_based`. Durées lues dans la
chute de courant, pas dans le temps d'alimentation du relais : **montée 25,7 s**,
**descente 21,3 s** (la montée est 20 % plus lente, le moteur soulève le tablier).
`packages/shelly-plus-2-pm-cover.yaml` écrit et validé : cover `current_based`, relais
passés en `internal`, décodage du bouton mural en YAML (provisoire, à céder au composant).

**Cover en service depuis le 2026-07-25.** Position en %, butées par chute de courant,
bouton mural (montée / descente / STOP simultané) fonctionnels. Interpolation vérifiée à
3,9 %/s contre 3,89 %/s théoriques.

⚠️ **Piège `current_based` résolu — à connaître avant de réutiliser ce package.** Le
contrôle `malfunction_detection` teste `courant_du_circuit_opposé > moving_threshold`
**à chaque `loop()`, sans aucun délai de grâce** (contrairement à la détection de butée,
gardée par `start_sensing_delay`). Toute inversion directe de sens le déclenche donc en
faux positif, car l'ADE7953 moyenne sur 1 s et rapporte encore le courant moteur : le
volet s'arrête au lieu de s'inverser, depuis le bouton **comme depuis HA**. Corrigé par
les capteurs `open_current` / `close_current` qui masquent un canal pendant
`metering_settle_ms` après l'ouverture de son propre relais. **Le masque ne suffit pas
seul** : `current_based` lit la dernière valeur *publiée*, donc le zéro doit être publié
**synchronement** dans le `on_turn_off` du relais (l'action de direction s'exécute dans la
même pile d'appels, avant le `loop()` suivant). Un relais réellement soudé reste détecté,
avec 2 s de retard.

**Écart réel entre les 2 contacts du STOP : 4 ms** (mesuré on-device). `stop_detect_window`
est à 120 ms, valeur de prudence posée avant mesure — 50 ms suffisent largement et
diviseraient par deux la latence du bouton mural.

Le device consomme le composant externe **`smart_cover`**
([AntorFr/esphome-smart-cover](https://github.com/AntorFr/esphome-smart-cover), épinglé
`ref: v0.1.0`), qui apprend les durées réelles sur les courses butée-à-butée et les
maintient à jour. **Les durées des substitutions ne sont plus qu'un amorçage** : les
valeurs qui font foi sont apprises et persistées en NVS (montée 26,4 s, descente 22,0 s
au 2026-07-25). Validation détaillée dans le `status.md` du repo du composant.

**Suivi solaire déployé (v0.2.0, non éprouvé).** Baie **est à 85°** (axe de la maison
174,9°/354,9° calculé depuis deux points GPS de la façade ; la vitre regarde à l'est de
cet axe), **200 cm** vitrés au sol, `closed_position: 23%` (lame finale posée, ajours
encore ouverts). `max_penetration: 50 cm` en valeur de départ, à caler sur l'ombre réelle.
Heure par **SNTP**, pas par HA : la géométrie se calcule ici et ne doit pas dépendre de HA.
L'interrupteur « Suivi solaire » démarre à **OFF** ; c'est une automatisation HA (prévisions
météo) qui décidera quand l'armer. Tout mouvement manuel le coupe ; un **appui long sur
STOP** le rallume.

**Volet salon 1 / second Shelly Plus 2PM (2026-08-11) :** `livingroom-shutter-1.yaml` créé
(étape 1 / calibration, relais bruts) et **flashé en série** (ESPHome 2026.7.4, désormais en
venv `.venv/` local au repo). Remplacera `cover.salon_volet_roulant_1` (nommé `-1` car
l'entité HA l'était — salon multi-volets présumé). Puce sondée par esptool avant flash :
ESP32-U4WDH **rev 3.1 dual-core** — jumelle de la cuisine, donc PCB v0.1.9 attendu (aucun
warning i2c/ade7953 au boot). Boot vérifié, WiFi joint, mDNS OK (config_hash du build).
☠️ **Gotcha durable** (documenté dans l'en-tête de `packages/shelly-plus-2-pm.yaml`) : la
flash embarquée du U4WDH vit sur des pads SPI définis en eFuse (CLK:6 Q:17 D:8 HD:11 CS:16)
→ le stub esptool ne la voit pas (« Failed to communicate with the flash chip », mort au
premier bloc quelle que soit la vitesse) — **`--no-stub` obligatoire**. Matériel de flash :
VoltLink, EN+IO0 câblés = auto-reset esptool, zéro manipulation.

**Volet salle à manger 1 EN SERVICE, suivi solaire compris (2026-08-13).** L'ex `shutter-2`
(Gen3) posé et renommé `dining-shutter-1` — remplace `cover.salle_a_manger_volet_roulant_1`.
**Premier empilement du package cover sur le hardware Gen3 : zéro adaptation**, le pari des
ids communs tenu. Mesures sur l'unité : relais 1/A = montée 26,4 s, relais 2/B = descente
22,7 s, moteur **poids plume 0,117 A / 26 W** → seuils sur mesure **0,06 / 0,3 A** (les
défauts 0,2/0,8 ne l'auraient jamais vu bouger !), signes −1/−1, boutons **croisés comme le
salon** (la cuisine est l'exception de la maison), `closed_position` **25 %** (12 au salon,
23 en cuisine — trois volets, trois personnalités). Géométrie solaire héritée du salon
(265°, fov 62°, arbres 11°, 50 cm, 200 cm confirmés). Première décision autonome validée à
14h11 (soleil hors champ → grand ouvert). Reste côté HA : migrer l'ancienne entité, armer
le suivi au quotidien.

**Deux Shelly 2PM Gen3 en staging (2026-08-11) :** `shutter-1.yaml` / `shutter-2.yaml`
(noms génériques volontaires — pièces non affectées, à renommer à la pose) + nouveau
package `packages/shelly-2pm-gen3.yaml` : ESP32-C3 8 Mo, même ADE7953 que le Plus 2PM,
**mêmes ids d'entités** → le package cover s'empilera tel quel. Les deux flashées en
série (stub OK sur C3 — le `--no-stub` est propre au U4WDH), sondées 8 Mo avant flash
(des C38F 4 Mo existent → boot loop si on déclare 8, cf. en-tête du package), vérifiées
en ligne : entités complètes via `/events`, ADE7953 répondant. MACs : shutter-1 =
`28:37:2f:30:12:e0`, shutter-2 = `e4:b0:63:e8:f5:64`.

**Volet salon 1 EN SERVICE (2026-08-11, posé au mur + calibré + cover validé).** Mesures
sur l'unité : relais 1/canal A = montée 28,1 s, relais 2/canal B = descente 25,0 s,
régime 0,60 A / ~137 W (plancher 0,018 A) → seuils 0,2 / **1,0** A (moteur plus gourmand
que la cuisine, obstacle relevé en proportion), signes puissance −1/−1. ⚠️ **Boutons
muraux CROISÉS vs la cuisine** (montée → entrée 2, descente → entrée 1) → le package
cover est désormais **paramétrable** (`input1_script`/`input2_script`, défauts inchangés).
Test fonctionnel OTA : close 24,9 s → CLOSED, open 27,1 s → OPEN, butées par chute de
courant. Piège rejoué au passage : l'API REST du web_server 2026 route par le **nom
d'entité** (`/switch/Relais 1/turn_on`, encodé), pas par un slug, et exige un
`Content-Length` sur les POST (sinon 411 silencieux).

**Salon 1 : suivi solaire déployé (2026-08-11, non éprouvé).** `smart_cover` v0.2.0 + sun.
Baie **ouest à 265°** (même axe de façade que la cuisine 174,9°/354,9°, côté opposé →
soleil d'après-midi/soirée), **200 cm** vitrés au sol (mesuré — l'amorçage cuisine tombait
juste), **`closed_position: 12%`** (mesuré : volet posé à la main lame au sol / fentes
ouvertes, position relue dans le device — zone de compression bien plus courte que les
23 % de la cuisine). `max_penetration: 50` à caler sur l'ombre réelle un après-midi
ensoleillé. « Suivi solaire » démarre OFF (automatisation HA à créer, comme la cuisine) ;
appui long STOP le réarme. Boutons muraux validés à l'usage après correction du bug de
contre-vérification croisée (commit `2a4920d`).

**Salon 1 : suivi solaire CALIBRÉ ET EN SERVICE (2026-08-11 16h00).** Calibration à un seul
geste : l'utilisateur a calé le volet à 27,1 % soleil entrant (15h55, soleil az 222,6°/él
51,2°) ; inversion du modèle → **`max_penetration: 20 cm`** (pièce stricte — la cuisine
tolère 50). **`fov_left: 62°`** encadré par deux observations (« n'entre pas » à γ=−64,
« entre » à γ=−58) : l'embrasure coupe le rasant que la géométrie pure compterait.
Validation immédiate : après OTA + recalage butée basse + armement, le cerveau a remonté
le volet de lui-même à 26,2 % (= sa cible, ton calage corrigé de la course du soleil).
⚠️ À savoir : **la position ne survit pas à un OTA** (préférences invalidées) — le cover se
recale au premier contact de butée ; après un flash, une course vers une butée resynchronise.

**Prochaines étapes (volet) :**
- [ ] Salon 1 : côté HA, brancher les consommateurs de l'ancien `cover.salon_volet_roulant_1`
      sur le nouveau cover (et retirer l'ancien module).
- [ ] Salon 1 : automatisation HA (prévisions météo) pour armer « Suivi solaire » au
      quotidien (aujourd'hui il est armé manuellement).
- [x] Comportement du soir calibré (2026-08-11) : `max_penetration` détendu à **50 cm** le
      jour même (20 mesurés = plancher de tolérance, trop sombre au goût de l'utilisateur —
      historique en commentaire du YAML) ; **`min_elevation: 11°`** mesuré sur la ligne
      d'arbres ouest (soleil masqué entre 9,5° et 12°, rapport utilisateur ±15 min).
      Validé en direct : à 20h42 le volet s'est rouvert en grand de lui-même, soleil
      derrière les arbres. Cycle complet du suivi éprouvé sur une journée.
- [x] Vérifier la justesse d'un `cover.set_position` intermédiaire (40 %) — validé.
- [ ] **2026-07-26 au matin** : mesurer la profondeur du tapis de lumière volet ouvert, à une heure notée, pour recaler le modèle et régler `max_penetration`.
- [ ] Ajouter une coupure thermique au package (le `shelly-pro-2-pm.yaml` en a une à 90 °C, celui-ci n'en a pas — la sonde monte à 54 °C après une série de courses).
- [ ] Généraliser aux autres volets : `packages/shelly-plus-2-pm*.yaml` sont prévus pour, seules les valeurs mesurées changent d'un volet à l'autre.
- [ ] Quand `smart_cover` v0.2 sortira (arbitrage des commandes), retirer le décodage bouton provisoire de `packages/shelly-plus-2-pm-cover.yaml`.
- [ ] Déclarer le `cover.current_based` et supprimer le bloc calibration du device.
- [x] Vérifier côté HA que le vrai `pool-filtering-relay` a bien récupéré son nom — fait le
      2026-08-11 : re-flashé OTA avec la config à jour (il tournait sur un firmware ancien,
      mDNS à moitié muet, capteurs d'énergie absents) ; `Energy Filtration`/`Énergie
      Électrolyse` (kWh, `total_increasing`) désormais éligibles au tableau Énergie de HA.
- [ ] Créer le repo `esphome-sun-cover` (composant `sun_cover` : géométrie solaire, modes, arbitrage bouton).

---

**État :** Fleet de devices ESPHome (un YAML par device à la racine, packages mutualisés). En cours : limiteur de courant soft sur `timothee-bed-light` (bande **WS2811 5V** à boules qui fait brown-out l'ESP32). Diagnostic posé : crash à ~0,8 A (palier 56% blanc OK / 57% crash) → l'ESP reset et ouvre le relais `power_supply`. À 0,8 A sur une alim 10A, c'est un **défaut du chemin d'alim** (fil/connecteur PSU→carte), pas un problème de budget. `max_current_ma: 700` posé comme pansement (throttle physique, HA reste à 100%).

**Prochaines étapes :**
- [x] **Linky : flasher** le nouveau barème en OTA — fait le 2026-08-11.
- [ ] Dette repérée au passage : le capteur « Prix kWh Rouge HP » porte l'id `HPJV` et vit
      isolé en bas de `linky.yaml` — à renommer `HPJR` dans un commit à part.
- [ ] **Vrai fix : câble/connecteur d'alim PSU→carte** (gros/court) → doit restaurer le blanc plein (~3,6 A).
- [ ] Condo ~1000 µF sur la rail 5V de l'ESP (amont du relais, PAS sur la bande — en aval l'inrush aggrave le brown-out).
- [ ] Tester le retrait de `power_supply: relay` (supprime l'inrush de fermeture).
- [ ] Limite connue de la PR esphome#15348 : throttling inactif pendant les effets → le cap 700 ne protège que le statique.
- [ ] Une fois la PR mergée : remplacer `github://pr#15348` par une release ESPHome, propager aux autres bandes (`parent-bed-light`, `smart-bed-parent`, `daynight-light`…).
