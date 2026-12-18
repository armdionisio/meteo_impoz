# Station météo IoT

Mesure de données environnementales, publication sur ThingSpeak et affichage dans un tableau de bord web.

🌐 **[Voir le tableau de bord](https://armdionisio.github.io/meteo_impoz/)** (la station peut être hors ligne)

## Organisation

| Élément | Contenu |
|---|---|
| `index.html` | Tableau de bord : lit le canal ThingSpeak 3254668 et trace les 2 dernières heures avec Chart.js |
| `firmware-stm32/` | Firmware STM32F042 (projet Keil et STM32CubeMX) |
| `scripts/receive.py` | Enregistre dans un CSV les mesures reçues par la liaison série |
| `scripts/send_values.py` | Envoie des valeurs de test au canal ThingSpeak |
| `data/` | Mesures enregistrées |

`index.html` reste à la racine, car GitHub Pages le publie depuis cet emplacement.

## Firmware STM32

- **BME280** : température, humidité et pression
- **SCD30** : CO₂, température et humidité
- **RF95 (LoRa, 434 MHz)** : initialisé, l'envoi radio est encore désactivé dans `main.c`
- Les mesures sont envoyées au PC au format CSV par la liaison série.
- La tension de batterie et les particules fines (PM2.5, PM10) sont pour l'instant des valeurs fixes d'exemple.

Ouvrir `firmware-stm32/MDK-ARM/ptutMeteoStation.uvprojx` dans Keil µVision pour compiler.

## Scripts

À lancer depuis la racine du dépôt :

```bash
pip install -r scripts/requirements.txt
python scripts/receive.py                  # port COM3 par défaut, à adapter

export THINGSPEAK_API_KEY="votre_cle"      # PowerShell : $env:THINGSPEAK_API_KEY="votre_cle"
python scripts/send_values.py
```

La clé d'écriture ThingSpeak ne doit jamais être ajoutée au dépôt.
