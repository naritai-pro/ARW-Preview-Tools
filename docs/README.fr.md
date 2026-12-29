# ARW Preview Tools

Français · [English](../README.md) · [0BSD](../LICENSE)

Affichez les miniatures et l’aperçu de vos fichiers ARW Sony dans l’Explorateur de fichiers. Un double-clic ouvre l’image en haute résolution dans **Microsoft Photos**.

**Configuration requise** · Windows 11 x64 et Microsoft Photos. Les outils ont été testés avec le Sony α7R VI (ILCE-7RM6). La compatibilité avec les autres appareils Sony dépend du format ARW. Le programme extrait le plus grand JPEG intégré disponible, jusqu’à 9984 × 6656 pixels sur ce modèle. Il ne développe pas les données RAW.

## Installation

1. [Téléchargez le programme d’installation](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). Le fichier EXE n’est pas signé numériquement. Avant de l’exécuter, comparez son empreinte SHA-256 à celle de la [page de la dernière version](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest).
2. Lancez `ARW-Preview-Setup-x64.exe` et installez les outils pour votre compte Windows.
3. Dans **Paramètres → Applications → Applications par défaut**, recherchez `.arw` et sélectionnez **ARW High Resolution Preview**.

## Parcourir les photos

- Dans l’Explorateur de fichiers, choisissez **Afficher → Grandes icônes**. Utilisez `Alt` + `P` pour afficher ou masquer le volet de visualisation.
- Double-cliquez sur un fichier ARW. Dans Photos, passez d’une image à l’autre dans le même dossier avec les touches `←` / `→` ou les flèches sur les bords de l’image. Utilisez la molette pour zoomer.

Le programme prépare sur le disque local jusqu’à 22 photos précédentes et 22 suivantes. Chaque fenêtre ouverte peut ainsi occuper plusieurs centaines de Mo. Un court délai est possible si vous faites défiler les images très vite.

Photos affiche une copie JPEG temporaire. Le fichier ARW d’origine reste intact. Pour conserver vos retouches, enregistrez-les dans un autre dossier. Les copies temporaires non modifiées sont supprimées à la fermeture de la fenêtre.

## Désinstallation

Rétablissez d’abord **Microsoft Photos** comme application par défaut pour `.arw`. Fermez les fenêtres Photos concernées et le volet de visualisation de l’Explorateur. Désinstallez **ARW Preview Tools** dans **Paramètres → Applications → Applications installées**.
