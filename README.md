# Système domotique intelligent basé sur l'IoT

Simulation d'une petite maison connectée. Un ESP32 virtuel mesure la température et la luminosité, commande un ventilateur et une lampe, puis envoie ses mesures en MQTT vers un tableau de bord Node-RED.

**Auteur :** Ayoub Farhaoui, Master 2I2S, module Internet des Objets, 2026–2027

**Simulation en ligne :** https://wokwi.com/projects/484737372356958209

![Tableau de bord et simulation](captures/test4_chaud_sombre.png)

## Architecture

```mermaid
flowchart LR
    A[DHT22<br/>température] --> C[ESP32<br/>règles]
    B[Photorésistance<br/>luminosité] --> C
    C --> D[LED bleue<br/>ventilateur]
    C --> E[LED jaune<br/>lampe]
    C -- MQTT --> F[Broker<br/>HiveMQ]
    F -- MQTT --> G[Node-RED<br/>tableau de bord]
```

La décision est prise dans l'ESP32. Sans réseau, les règles continuent de fonctionner ; seul l'affichage s'arrête.

## Règles

| Équipement | S'allume | S'éteint | Entre les deux |
|---|---|---|---|
| Ventilateur | température > 25 °C | température < 24 °C | garde son état |
| Lampe | luminosité < 300 lux | luminosité > 350 lux | garde son état |

L'écart entre les deux seuils (hystérésis) évite que l'équipement clignote autour du seuil.

## Montage

| Composant | Broche ESP32 |
|---|---|
| DHT22 | 4 |
| Photorésistance | 34 |
| LED jaune (lampe) | 18 |
| LED bleue (ventilateur) | 23 |

![Montage Wokwi](captures/montage_wokwi.png)

## Contenu du dépôt

| Dossier | Contenu |
|---|---|
| `wokwi/` | programme (`sketch.ino`), montage (`diagram.json`), bibliothèques (`libraries.txt`) |
| `node-red/` | tableau de bord à importer (`flows.json`) |
| `captures/` | captures des tests |

## Lancer le projet

### 1. Tableau de bord

Il faut Node.js 22.9 ou plus.

```
npm install -g node-red
node-red
```

1. Ouvrir http://localhost:1880
2. Menu > Gérer la palette > Installer : `@flowfuse/node-red-dashboard`
3. Menu > Importer : `node-red/flows.json`, puis Déployer
4. Ouvrir http://localhost:1880/dashboard/maison

### 2. Simulation

Ouvrir le projet Wokwi, cliquer sur le bouton vert et attendre `MQTT : OK`. Garder la fenêtre Wokwi visible, sinon la simulation ralentit ou s'arrête.

## Sujets MQTT

Broker public `broker.hivemq.com`, port 1883.

| Sujet | Exemple |
|---|---|
| `domotique-2i2s-k7x4/temperature` | `30.0` |
| `domotique-2i2s-k7x4/luminosite` | `100` |
| `domotique-2i2s-k7x4/ventilateur` | `ON` |
| `domotique-2i2s-k7x4/lampe` | `ON` |

Pour réutiliser le projet, remplacer `domotique-2i2s-k7x4` par un autre nom dans `sketch.ino` et dans les blocs MQTT de Node-RED.

## Tests

| Test | Température | Luminosité | Ventilateur | Lampe | Capture |
|---|---|---|---|---|---|
| Normal | 22,0 °C | 502 lux | OFF | OFF | [voir](captures/test1_normal.png) |
| Chaud | 30,0 °C | 502 lux | ON | OFF | [voir](captures/test2_chaud.png) |
| Sombre | 22,0 °C | 100 lux | OFF | ON | [voir](captures/test3_sombre.png) |
| Chaud et sombre | 31,0 °C | 100 lux | ON | ON | [voir](captures/test4_chaud_sombre.png) |
| Hystérésis | 31, puis 24,5 °C | 100 lux | reste ON | ON | [voir](captures/test5_hysteresis.png) |
| Plus de message | – | – | – | – | [ESP32 affiché « Hors ligne »](captures/test6_hors_ligne.png) |

## Limites

- Tout est simulé : deux LED représentent la lampe et le ventilateur.
- Le broker est public, sans mot de passe ni chiffrement. Il ne convient pas à une vraie maison.
- Le tableau de bord affiche l'état des équipements, mais ne permet pas de les commander.
