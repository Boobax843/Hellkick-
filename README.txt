HELLKICK / FELUCCA - PREMIER PAQUET DE TRAVAIL

Contenu :
- eng_hellkick.c : premier moteur autonome de kick (oscillateur sinus, pitch drop, corps, clic, drive, decay).
- core.h : NENGINES augmente d'une place, sans changer les indices existants.
- engines.c : inclut et enregistre HELLKICK à l'index 14, après SLICE (si activé).
- params.c : ajoute le nom HELLKICK à la liste des moteurs. Les pages EDIT 1/2 sont déjà génériques.

STATUT IMPORTANT : brouillon d'intégration, PAS encore compilé avec le SDK/HAL FELUCCA ni testé sur FM-1.
Le test syntaxique effectué sur eng_hellkick.c utilise des déclarations factices; il ne remplace pas une compilation du firmware.
Ne flasher pas ce code sur le module. Avant cela, il faut vérifier le build.py, les tables générées et compiler le firmware complet.
