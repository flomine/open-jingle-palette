<!-- Tradução de 11-troubleshooting.md: manter os arquivos atualizados no mesmo commit. -->

# 11. Solução de problemas

[English](11-troubleshooting.md) | [Français](11-troubleshooting.fr.md) | [Español](11-troubleshooting.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Usar no teatro](10-theatre.pt.md) · Próximo: [Projetos](12-projects.pt.md)

## Sem som

- Veja a mensagem na parte de baixo da janela. *Não foi possível abrir nenhum dispositivo de áudio;
  funcionando sem som* significa que nenhuma saída funciona: verifique se a placa de som está
  conectada e não está em uso exclusivo por outro programa, e depois escolha-a de novo em
  **Configurações → Dispositivo de saída**.
- Verifique o controle de **Volume** principal, o volume do botão (**Volume e efeitos…**)
  e o volume do sistema.
- Com uma placa de som USB conectada depois que o programa iniciou, escolha-a nas configurações.

## Um botão está vermelho

- **arquivo não encontrado**: o arquivo foi movido, renomeado ou apagado. Clique com o botão direito no botão e
  escolha **Atribuir um arquivo…** para localizá-lo de novo. O caminho completo esperado aparece na
  parte de baixo do menu do botão.
- **não pode ser tocado**: o arquivo existe, mas não pode ser decodificado. Passe o mouse sobre o botão para ver
  o motivo e tente converter o arquivo para WAV ou MP3.

## O stream não toca

- Verifique o endereço em um navegador ou em outro player.
- *Falha na conexão* é seguida do motivo informado pelo servidor. Algumas emissoras exigem
  o endereço exato do stream (muitas vezes terminado em `.mp3`, `.aac` ou `/live`), não o
  endereço do site delas.

## O MIDI não faz nada

- Conecte o controlador antes de abrir a janela MIDI e depois escolha-o em
  **Entrada MIDI**.
- Aperte um pad com a janela MIDI aberta: se nada aparecer como *Recebido*, o controlador não
  é visto pelo sistema. No Windows, feche os outros programas que possam estar usando-o.
- Enquanto a janela MIDI está aberta, o controlador não toca nada: feche-a.

## O Windows avisa sobre o instalador

O instalador ainda não é assinado, então o Windows SmartScreen mostra *O Windows protegeu o seu
computador*. Clique em **Mais informações** e depois em **Executar assim mesmo**.

## O macOS não abre o aplicativo

A versão para macOS está em beta e não é assinada pela Apple. Clique no aplicativo com o botão direito, escolha
**Abrir** e confirme. Se o macOS disser que o aplicativo está danificado, execute
`xattr -dr com.apple.quarantine "/Applications/Open Jingle Palette.app"` no Terminal.

## O AppImage não inicia (Linux)

- Torne-o executável: `chmod +x OpenJinglePalette-*.AppImage`.
- Se um erro mencionar o FUSE, instale-o (`libfuse2` na maioria das distribuições, `libfuse2t64`
  no Ubuntu 24.04) ou inicie o AppImage com `--appimage-extract-and-run`.

## O idioma não mudou

O idioma escolhido nas configurações é aplicado na próxima inicialização.

## Recomeçar do zero

As paletas e as configurações ficam guardadas aqui:

| O quê | Linux | Windows |
|-------|-------|---------|
| Paletas | `~/.local/share/OpenJinglePalette/OpenJinglePalette/palettes.json` | `%APPDATA%\OpenJinglePalette\OpenJinglePalette\palettes.json` |
| Configurações | `~/.config/OpenJinglePalette/OpenJinglePalette.conf` | Registro, `HKCU\Software\OpenJinglePalette` |

Feche o programa e renomeie estes arquivos (não os apague, eles podem ser úteis para
relatar um problema): ele recomeça como no primeiro dia.

## Relatar um problema

O programa mantém um **arquivo de registro** que ajuda a achar a causa de um problema. Ele registra a
versão, o sistema, os dispositivos de áudio e MIDI e os eventos úteis: sons que não podem
ser encontrados ou tocados, projetos abertos e salvos, medições que falharam, um stream que
para, e as mensagens de erro do Qt e do FFmpeg. Nada é enviado para lugar nenhum: você decide
se vai compartilhá-lo. A sua pasta pessoal aparece nele como `~`.

- O registro é `openjp.log`, na pasta `logs` ao lado das paletas (veja a tabela
  acima). As últimas três execuções são guardadas como `openjp.1.log`, `openjp.2.log` e `openjp.3.log`.
- Em **Sobre**, **Abrir a pasta do registro** a mostra, e **Copiar as informações de diagnóstico**
  copia a versão, o sistema e as últimas linhas do registro, prontas para colar em um relatório.
- Um registro que não termina com *Closed normally* pertence a uma execução interrompida
  (uma falha, ou o computador foi desligado).
- Para achar um problema que acontece durante um show, marque antes **Registro detalhado (cada toque em um
  botão)** nas [configurações](08-settings.pt.md): cada botão apertado passa então a ser
  gravado também. Desmarque depois, o arquivo cresce mais depressa.

## Ainda travado?

Abra uma [issue](https://github.com/flomine/open-jingle-palette/issues/new?template=bug_report.yml),
em inglês ou em francês, com a sua versão (mostrada em **Sobre**) e o seu sistema, e cole as informações de
diagnóstico copiadas de **Sobre**.
