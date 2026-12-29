# ARW Preview Tools

Português do Brasil · [English](../README.md) · [0BSD](../LICENSE)

Veja miniaturas e prévias dos arquivos ARW da Sony no Explorador de Arquivos. Clique duas vezes para abrir a foto em alta resolução no aplicativo **Fotos da Microsoft**.

**Requisitos** · Windows 11 x64 e Fotos da Microsoft. As ferramentas foram testadas com a Sony α7R VI (ILCE-7RM6). A compatibilidade com outras câmeras Sony depende do formato ARW. O programa extrai o JPEG incorporado de maior resolução disponível, de até 9984 × 6656 pixels nesse modelo. Não faz a revelação do RAW.

## Instalação

1. [Baixe o instalador](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe). O arquivo EXE não tem assinatura digital. Antes de executá-lo, compare o hash SHA-256 com o publicado na [página da versão mais recente](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest).
2. Execute `ARW-Preview-Setup-x64.exe` e instale as ferramentas para a sua conta do Windows.
3. Em **Configurações → Aplicativos → Aplicativos padrão**, procure `.arw` e selecione **ARW High Resolution Preview**.

## Navegar pelas fotos

- No Explorador de Arquivos, escolha **Exibir → Ícones grandes**. Pressione `Alt` + `P` para exibir ou ocultar o painel de visualização.
- Clique duas vezes em um arquivo ARW. Use as teclas `←` / `→` ou as setas nas laterais da imagem para ver outras fotos da mesma pasta. Ajuste o zoom com a roda do mouse.

O programa prepara no disco local até 22 fotos anteriores e 22 seguintes. Cada janela aberta pode ocupar centenas de MB. Se você passar pelas fotos muito rápido, talvez precise aguardar alguns segundos.

O aplicativo Fotos exibe uma cópia JPEG temporária. O ARW original permanece intacto. Para manter suas edições, salve-as em outra pasta. Ao fechar a janela, o programa apaga as cópias temporárias que não foram alteradas.

## Desinstalação

Primeiro, volte a definir o **Fotos da Microsoft** como aplicativo padrão para `.arw`. Feche as janelas do Fotos abertas a partir de arquivos ARW e o painel de visualização do Explorador. Desinstale o **ARW Preview Tools** em **Configurações → Aplicativos → Aplicativos instalados**.
