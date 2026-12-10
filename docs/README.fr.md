# D2Lens — Français

Diagnostic K-line hors ligne pour Discovery 2 Td5, avec ESP32 et TJA1021 : ECU moteur, SLABS, BCU et capteur inertiel optionnel.

[![Offrez-moi un café avec PayPal](https://img.shields.io/badge/Offrez-moi%20un%20caf%C3%A9-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)

## Captures d'écran

<p align="center"><img src="screenshots/landscape-ecu.png" alt="Vue paysage : compte-tours, compteur de vitesse et tuiles moteur" width="760"></p>

<p align="center"><img src="screenshots/connect.png" alt="Onglet Connexion" width="160"> <img src="screenshots/gauges-ecu.png" alt="Instruments moteur" width="160"> <img src="screenshots/faults.png" alt="Onglet Défauts" width="160"> <img src="screenshots/diagnostics.png" alt="Onglet Diagnostic" width="160"> <img src="screenshots/attitude.png" alt="Onglet Assiette" width="160"></p>

<p align="center"><sub>Captures réalisées avec des données simulées, pas sur un véhicule réel.</sub></p>

## Démarrage

Installer PlatformIO et définir un mot de passe WiFi personnel dans `src/config.h`. Compiler avec `pio run`, puis charger par USB avec `pio run --target upload`. Rejoindre **D2LENS** et ouvrir **http://192.168.4.1**. Le mot de passe distribué est **change-me-d2lens** : le remplacer avant utilisation.

Choisir Français dans le menu Langue de l'onglet Connecter, ou utiliser `?lang=fr`. Le navigateur mémorise la langue. Page, messages, états, défauts et confirmations fonctionnent sans internet. Pour la console série, définir `TD5_LOG_LANGUAGE=2` dans `platformio.ini` et recompiler.

## Utilisation

Mettre le contact et choisir un seul calculateur. SLABS nécessite un véhicule arrêté et peut exiger une coupure puis remise du contact après déplacement. Le mode développeur autorise le BCU et les opérations sur le véhicule ; les actionneurs demandent confirmation, moteur arrêté et contact mis. Ce mode n'est pas un mot de passe supplémentaire.

Les lectures BCU sont brutes. Les réglages sont regroupés par fonction. Leurs valeurs restent indéterminées tant que leur correspondance avec les octets est inconnue. Noms d'actionneurs et interprétation des bits restent à vérifier. L'export conserve les données originales et une copie des textes traduits. Après un échec SecurityAccess, demander explicitement un nouvel essai.

Les exports de configuration utilisent le schéma de catalogue version 2, avec des identifiants sémantiques `id` à la place des numéros de position `slot`. Les libellés sont traduits et regroupés par fonction ; la correspondance des octets et les valeurs actuelles restent à confirmer.

L'IMU utilise GPIO1/GPIO3 et désactive la console série. Son activation ou désactivation redémarre la carte. Calibrer à l'arrêt, sur terrain plat. Les couleurs affichées ne constituent pas des limites de conduite sûre. L'onglet Inclinaison n'apparaît que si le capteur répond ; la limite affichée est de 45° en tangage comme en roulis.

L'onglet Connecter reste toujours disponible (calculateur, Déconnecter, mode développeur). Cadrans affiche deux cadrans et quatre tuiles par groupe ; Défauts s'allume en orange avec le nombre de défauts lus. En paysage, les groupes sont à gauche et les onglets à droite.

## Développement et licence

Régénérer les traductions avec `python3 tools/generate_i18n.py`. Vérifier avec `bash test/host/run.sh`, puis `npm ci` et `npm test`. Code original sous GPL-3.0-only ; attributions et conditions des données dans `NOTICE.md`. Brochage, mise à jour du firmware et détails dans le [README principal](../README.md).

## Algorithme seed-to-key BCU

D2Lens inclut l’algorithme seed-to-key BCU, **actuellement en cours de test**. Le calcul de la clé ne confirme pas l’accès : la BCU doit renvoyer une réponse `67 02` valide. La [description détaillée](BCU_SEED_KEY.fr.md) présente les constantes, rotations, cas particuliers, ordre des octets et exemples.

## Projet matériel

Le projet KiCad se trouve dans [hardware/](../hardware/). Copyright matériel : **2026 Vittorio Colao**. La licence originale **CERN-OHL-S-2.0** est conservée dans [hardware/LICENSE](../hardware/LICENSE), séparément de la licence du firmware. Voir [hardware/LEGGIMI.md](../hardware/LEGGIMI.md) pour la documentation et les conditions originales CC-BY-SA-4.0 de l’empreinte ESP32.

## Soutenir le projet

D2Lens est gratuit et développé sur le temps libre. S'il vous a aidé avec votre Discovery, vous pouvez m'offrir un café :

[![Offrez-moi un café avec PayPal](https://img.shields.io/badge/Offrez-moi%20un%20caf%C3%A9-PayPal-00457C?logo=paypal&logoColor=white)](https://paypal.me/VittorioColao)
