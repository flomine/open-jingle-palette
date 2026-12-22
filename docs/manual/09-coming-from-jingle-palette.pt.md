<!-- Tradução de 09-coming-from-jingle-palette.md: manter os arquivos atualizados no mesmo commit. -->

# 9. Vindo do Jingle Palette

[English](09-coming-from-jingle-palette.md) | [Français](09-coming-from-jingle-palette.fr.md) | [Español](09-coming-from-jingle-palette.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Configurações](08-settings.pt.md) · Próximo: [Usar no teatro](10-theatre.pt.md)

O Open Jingle Palette lê as paletas do Jingle Palette 4.x para Windows.

## Importar as suas paletas

1. Copie a pasta inteira do Jingle Palette, com os seus sons, para o computador (no Windows ela pode ficar
   onde está).
2. Na aba **Paletas**, clique em **Importar…** e escolha o arquivo `palette.ini` dessa
   pasta.
3. Todas as paletas são adicionadas depois das suas, com seus botões, volumes e loops. Uma mensagem
   diz quantas foram importadas e quantos sons não foram encontrados.

Os caminhos são convertidos automaticamente:

- os caminhos relativos partem da pasta do `palette.ini`;
- os caminhos do Windows que não existem neste computador (outra letra de unidade, outra
  pasta) são procurados ao lado do `palette.ini`;
- no Linux, letras maiúsculas e minúsculas não precisam coincidir.

Os sons que ainda faltam aparecem em vermelho com *arquivo não encontrado*: reatribua-os com
**Atribuir** (veja o [capítulo 2](02-filling-a-palette.pt.md)).

## O que muda

| Jingle Palette | Open Jingle Palette |
|----------------|---------------------|
| Volume de 0 a 100 | Volume em decibéis (100 vira 0 dB, 50 vira −6 dB) |
| Salvar a paleta | Desnecessário: cada alteração é salva na hora |
| Teclas R, H, M, A, N, C, E, L, Esc | As mesmas teclas |
| Um arquivo para a hora certa | Bipes integrados ou qualquer som, jingle opcional, a cada hora |

E tudo o que é novo: jingles fixos, efeitos, modos de reprodução por botão, cores e
rótulos, MIDI, saída auxiliar, Linux… Veja a
[lista de recursos](../FEATURES.pt.md).
