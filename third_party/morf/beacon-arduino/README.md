# morfBeacon : émetteur embarqué (copie vendorée)

Copie **non modifiée** de `arduino/morfbeacon_emitter.h` du dépôt **morfBeacon**, version **0.8.1**.

Ne pas éditer ici : toute correction se fait en amont, puis la copie est resynchronisée. La recopie garantit un firmware compilable sans dépendre d'un dépôt externe.

Le partage porte sur le **protocole** `morfbeacon/1`, pas sur le code : la bibliothèque Qt ne peut pas tourner sur un ESP32, donc les deux émetteurs sont deux implémentations d'un même format.

Pour resynchroniser :

```bash
cp <morfBeacon>/arduino/morfbeacon_emitter.h third_party/morf/beacon-arduino/
```
