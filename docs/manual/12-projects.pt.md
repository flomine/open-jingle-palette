<!-- Tradução de 12-projects.md: manter os arquivos atualizados no mesmo commit. -->

# 12. Projetos

[English](12-projects.md) | [Français](12-projects.fr.md) | [Español](12-projects.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Solução de problemas](11-troubleshooting.pt.md) · Próximo: [Sons vinculados](13-linked-sounds.pt.md)

Um projeto guarda um show inteiro em um arquivo: as suas paletas, os seus jingles fixos, a pasta dos
seus sons e algumas configurações. Você pode ter um projeto por programa, peça ou turnê, e
levar um projeto a outro computador com os seus sons.

## A aba Projeto

A aba **Projeto** do painel lateral mostra o projeto que está aberto e tem os
comandos:

- **Novo…** cria um projeto vazio em um arquivo que você escolhe. A pasta desse arquivo
  vira a pasta de sons do projeto.
- **Abrir…** abre um arquivo de projeto (`.ojp`). Os projetos recentes são listados abaixo;
  clique duas vezes em um para abri-lo.
- **Salvar como…** guarda as paletas que você vê em um arquivo de projeto. É assim que as suas
  paletas atuais viram um primeiro projeto: nada se perde, e as paletas padrão continuam
  como estavam.
- **Fechar** volta às paletas padrão, as que você tinha antes de usar projetos.

O programa abre o projeto que estava aberto na última vez que rodou. Cada alteração é salva
no arquivo do projeto enquanto você trabalha, como acontecia com as paletas padrão. Um projeto não pode
ser aberto, criado nem fechado enquanto um som está tocando.

## A pasta de sons

A **Pasta de sons** de um projeto é a pasta onde ficam os seus sons. Os sons dentro dela são
salvos com um caminho relativo a ela, e a própria pasta é salva de forma relativa ao arquivo
do projeto. Assim, se você copiar a pasta inteira (arquivo do projeto e sons) para um pen drive, para
outro computador, mesmo sob outro sistema operacional, o projeto encontra os seus sons
de novo.

Os sons fora da pasta de sons mantêm o caminho completo, e os streams da web também. Escolha
outra pasta com **Escolher…**, ou **Nenhuma** para salvar todos os caminhos por inteiro.

## Sons ausentes

Quando um arquivo de som foi movido, renomeado ou apagado, o seu botão mostra um erro. O
botão **Sons ausentes…** da aba Projeto lista cada som que não foi encontrado,
uma vez, com os botões que o usam. O programa também avisa quando você abre um projeto
com sons ausentes.

- **Procurar em uma pasta…** procura os sons em uma pasta e nas suas subpastas. Ele compara
  primeiro o nome do arquivo (maiúsculas e minúsculas não importam, então também funciona quando um projeto
  vem do Windows). Se vários arquivos têm o mesmo nome, fica com o de mesmo tamanho
  e conteúdo que o original, usando a impressão digital salva com o projeto. Se um arquivo
  foi renomeado, ele o encontra pelo tamanho e pelo conteúdo.
- **Localizar…** (ou um clique duplo em uma linha) permite escolher o arquivo de um som. Se o
  arquivo tem o mesmo nome, o programa entende que a pasta inteira mudou de lugar e revincula os
  outros sons que estavam nessa pasta, desde que estejam lá.

Se vários arquivos têm o mesmo nome e nada os distingue, o programa não
adivinha: use **Localizar…**. Nada muda até você clicar em **Revincular**.

## Reunir os sons

Para levar um show completo em uma pasta, use **Reunir sons…** na aba Projeto. O
projeto precisa ter sido salvo antes. O programa copia cada arquivo de som que o projeto
usa para uma pasta **Sounds** ao lado do arquivo do projeto e depois faz dessa pasta a pasta de sons
do projeto. Depois disso, só a pasta do projeto (o arquivo `.ojp` e
`Sounds`) é o show inteiro: copie-a para um pen drive ou outro computador e abra-a.

- Cada arquivo é copiado uma vez, mesmo que vários botões o usem. Dois arquivos diferentes com o
  mesmo nome ganham «(2)», «(3)»… na cópia.
- Um som que já está na pasta **Sounds**, ou que tem uma cópia idêntica lá, não é
  copiado de novo.
- Os arquivos originais não são tocados, e nada é sobrescrito.
- O programa mostra o tamanho a copiar antes de começar, verifica o espaço livre e pode ser
  cancelado; nesse caso, ou se um arquivo não puder ser copiado, o projeto fica inalterado.
- Os sons que não foram encontrados ficam como estão (veja *Sons ausentes* acima); os streams da web
  não são copiados.

Os sons da hora certa (o sinal horário e o jingle tocado depois dele) são configurações
do programa, não fazem parte do projeto, então não são reunidos.

## Tudo em um pen drive

A partir da versão 1.8, o programa pode guardar suas configurações em um pen drive em vez do
computador, e a versão portátil do Windows e o AppImage do Linux passam a compartilhá-las.
Crie uma pasta vazia chamada **`openjp-data`** ao lado dos programas:

```
Pen drive
├── openjp-data/            as configurações, comuns aos dois
├── Windows/
│   └── OpenJinglePalette/  a versão portátil descompactada (openjp.exe)
├── Linux/
│   └── OpenJinglePalette-….AppImage
└── MeuShow/
    ├── MeuShow.ojp
    └── Sounds/
```

O programa procura essa pasta ao seu lado e até duas pastas acima. Se a encontrar, as
configurações, as paletas padrão, os backups automáticos e os registros são gravados nela.
Caso contrário, tudo fica no computador, como antes. Para verificar se a
pasta está sendo usada, abra **Configurações**, aba **Exibição**: ela mostra **Configurações salvas em:** e a pasta.

- Na primeira vez, a pasta recebe as configurações e as paletas padrão do computador em uso,
  que ficam como estavam.
- Os arquivos do pen drive são lembrados em relação a ele: a letra da unidade não importa.
- As saídas de áudio e o dispositivo MIDI são lembrados para cada sistema, pois os nomes são
  diferentes: escolha-os uma vez no Windows e outra no Linux.
- Sons que estão apenas em um computador não viajam: use um projeto e **Reunir sons…**.
- Use um pen drive formatado em exFAT e ejete-o corretamente. Se o Linux se recusar a
  executar o AppImage a partir do pen drive, copie-o para o computador junto com a pasta
  `openjp-data` e, ao terminar, copie essa pasta de volta para o pen drive.

## O que um projeto guarda

- todas as paletas, com o tamanho da sua grade, e os jingles fixos;
- as configurações dos botões: som, rótulo, cor, volume, efeitos, posições, modo de reprodução;
- a paleta que estava exibida, a **Mixagem automática**, a **Repetição automática**, o **Toque para tocar** e o
  número de fileiras de jingles fixos.

O programa também registra o tamanho e uma impressão digital de cada arquivo de som quando salva
o projeto. A impressão digital não muda se o arquivo for copiado ou renomeado; ela é usada
para encontrar um som de novo quando ele mudou de lugar.
