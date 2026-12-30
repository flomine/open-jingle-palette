<!-- Tradução de ROADMAP.md: manter os arquivos atualizados no mesmo commit. -->

# Roteiro

[English](ROADMAP.md) | [Français](ROADMAP.fr.md) | [Español](ROADMAP.es.md) | Português (Brasil)

Este roteiro descreve para onde o Open Jingle Palette está indo. Ele se destina tanto a
estúdios de rádio quanto a companhias de teatro, que precisam conduzir o som de um espetáculo a partir de
uma lista de cues, sem margem para erros.

As versões seguem o [versionamento semântico](https://semver.org): uma versão menor (1.x)
adiciona recursos e sempre abre arquivos criados por versões 1.x anteriores; uma versão de correção
(1.x.y) só corrige erros; a 2.0 só virá se uma mudança quebrar a compatibilidade.

Situação: ✅ concluído · 🚧 em andamento · ⬜ planejado

---

## 1.0 — Primeira versão pública

O conjunto completo de recursos do Jingle Palette 4.4.5, mais as adições abaixo, testado em
equipamento real. As pré-versões são publicadas como `1.0.0-beta.N`.

### Já no código ✅

- Paletas de 30 botões, lista de paletas, importação de arquivos `palette.ini` do Jingle Palette
- Mixagem automática, repetição automática, toque para tocar; loop, pausar e retomar
- Modo de reprodução por botão e proteção contra parada
- Posição inicial por botão
- Efeitos por botão: volume, equalizador de 7 bandas, reverberação, tempo, tom e velocidade
- Cores e rótulos personalizados, configurações de fonte e tamanho do rótulo
- Jingles fixos (uma ou duas fileiras sempre visíveis)
- Hora certa, streams de rede
- Tela com contagem regressiva e aviso de fim, relógio, data, semana; medidor de picos estéreo
- Saída auxiliar para um encoder de streaming
- Controle MIDI com aprendizado
- Verificação de atualização, interface em inglês e francês
- Versões para Linux (AppImage) e Windows, publicadas a cada tag `v*`

---

## 1.1 — Grade flexível e edição de botões

As paletas deixam de ser limitadas a 30 botões, e os botões podem ser reorganizados livremente.

### Grade variável

- [x] Número de linhas por paleta, de 1 a 12, com botões **+ linha** e **− linha**
      e os mesmos comandos no menu de clique direito da grade
- [x] Inserir ou excluir uma linha em qualquer posição; as linhas seguintes se movem com ela
- [x] Número de colunas por paleta (por exemplo 4, 6 ou 8), para telas sensíveis ao toque e
      notebooks pequenos
- [x] **Segurança:** uma linha ou coluna com pelo menos um som atribuído não pode ser
      excluída. O programa cita os botões no caminho («Linha 4: os botões 19 e 22
      estão atribuídos») e propõe movê-los antes para botões livres
- [x] As paletas antigas abrem como 5 linhas de 6 botões; o arquivo de paletas guarda uma versão
      de formato, de modo que arquivos mais antigos sempre possam ser lidos
- [x] O aprendizado MIDI e os atalhos de teclado cobrem os botões adicionais

### Copiar, colar e mover

- [x] Copiar e colar um botão com todas as suas configurações (som, rótulo, cor, volume,
      efeitos, início, modo de reprodução): menu de clique direito e Ctrl+C / Ctrl+V
- [x] Colar em outra paleta ou nos jingles fixos
- [x] Arrastar e soltar para mover um botão (troca de lugar com o destino), Ctrl+arrastar para copiar. Um simples
      toque toca na hora, então o arrasto começa com **Shift** (mover) ou **Ctrl** (copiar) pressionado
- [x] **Colar só as configurações:** aplicar volume, efeitos e cor de um botão a
      outros sem mudar os seus sons
- [x] **Segurança:** colar sobre um botão atribuído pede confirmação; nada pode
      ser alterado enquanto o botão está no ar ou enquanto o modo de espetáculo está ligado (veja a 1.8)
- [x] Desfazer para essas operações (veja a 1.8)

### Interface

- [x] **Esquema de cores claro** ao lado do escuro, escolhido nas configurações e aplicado
      na hora
- [x] **Indicadores dos cantos como ícones** em vez de letras, sobre discos escuros, e tinta escolhida pelo
      contraste com a cor de cada botão
- [x] **Painel lateral à esquerda ou à direita**, escolhido nas configurações
- [x] Uma interface mais refinada: títulos de seção, campos, controles, menus, dicas e
      barras de rolagem

---

## 1.2 — Projetos

Um show se torna um projeto autônomo que pode ser levado a outro computador.

- [x] **Arquivo de projeto** por show, com as suas paletas, jingles fixos, listas de cues e
      configurações
- [x] **Pasta raiz de sons** por projeto: os sons dentro dela são guardados com caminhos
      relativos a ela, de modo que o projeto inteiro possa se mudar (pen drive, outro PC, outro
      sistema operacional)
- [x] Lista de projetos recentes; abrir o último projeto ao iniciar
- [x] **Revincular arquivos ausentes:** uma janela lista os sons que não foram encontrados e
      os procura em uma pasta escolhida, pelo nome e depois pelo tamanho e pela
      impressão digital do conteúdo para distinguir arquivos com o mesmo nome; uma escolha pode revincular todos
      os arquivos de uma pasta que mudou de lugar de uma só vez
- [x] **Reunir o projeto:** copiar todos os sons usados pelo projeto para a sua pasta, para
      levar um show completo em uma pasta
- [x] Importar as paletas atuais para um primeiro projeto (migração a partir da 1.1)

---

## 1.3 — Edição de som

Controle preciso de como cada som começa e termina.

- [x] **Editor de forma de onda** para cada botão, com zoom e cursor de reprodução
- [x] **Corte:** pontos de entrada e de saída (cortar o começo e/ou o fim)
- [x] **Deslocamento:** começar um pouco depois do ponto de entrada, separado do
      corte para que os loops continuem usando a região cortada
- [x] **Fade in e fade out** por botão, com escolha da curva (linear,
      logarítmica, em S)
- [x] **Controle de volume em cada botão**, travado por padrão; o clique direito o trava ou
      destrava, e um cadeado mostra o seu estado; um controle travado ignora o mouse
      e a roda
- [x] **Normalização de volume** (EBU R128) por botão ou para uma paleta inteira, de modo
      que todos os sons comecem no mesmo nível
- [x] Pan (esquerda / direita)
- [x] Interface em **italiano, espanhol, alemão, grego e húngaro**, além de inglês e francês
- [x] Pré-escuta dentro do editor na saída de pré-escuta (veja a 1.9)

---

## 1.4 — Sons vinculados

Um toque inicia uma sequência inteira de sons.

- [x] **Grupos:** vincular dois ou mais botões; apertar qualquer um deles (ou um botão do grupo)
      inicia todos
- [x] Cada membro tem o seu próprio **atraso**, volume e efeitos (por exemplo: trovão,
      chuva 2 s depois, uma porta batendo aos 5 s)
- [x] **Ações sobre outros sons:** uma etapa de grupo pode parar um som, fazer fade dele até um nível
      dado (um ambiente descendo a −12 dB), fazer fade out ou reiniciá-lo
- [x] Parar um grupo para todos os seus membros pendentes e em reprodução
- [x] Os botões vinculados mostram um selo com o nome do grupo
- [x] Os grupos podem incluir jingles fixos e sons de outras paletas do projeto
- [x] **Ducking:** enquanto este som toca, os outros sons (todos, os da sua paleta ou
      os membros de um grupo escolhido) são abaixados de uma quantidade definida e voltam depois
      (uma voz sobre uma trilha musical)

### Diagnóstico

Para facilitar o relato e a correção dos problemas.

- [x] **Arquivo de registro** (`openjp.log`) na pasta de dados do programa, renovado a cada início
      com as últimas execuções guardadas: versão, sistema, versões do Qt e do FFmpeg, dispositivos de áudio e
      MIDI, depois os eventos úteis (arquivos ausentes ou ilegíveis, dispositivo de áudio aberto
      ou recusado, projetos abertos e salvos, medições que falharam, desconexões de stream) e as
      mensagens de erro do Qt e do FFmpeg
- [x] Opção de **registro detalhado** nas configurações, desligada por padrão: cada toque em um botão e cada
      início e parada de um som, para reproduzir um problema ocorrido durante um show
- [x] Na janela Sobre: **Abrir a pasta do registro** e **Copiar as informações de diagnóstico**
      para colar em um relatório de erro
- [x] Nada pessoal no registro (a pasta pessoal é trocada por `~`) e nada é enviado
      automaticamente: o usuário escolhe compartilhá-lo
- [x] Uma seção «Relatar um problema» no capítulo de solução de problemas do manual

---

## 1.5 — Mais efeitos

Mais maneiras de modelar o som de cada botão, para rádio e teatro. Todos os efeitos são por
botão e usam a cadeia de efeitos e a janela de efeitos já existentes.

- [x] **Predefinições de efeitos:** um clique para «telefone», «atrás de uma porta», «megafone»,
      «catedral», «sala pequena»; feitas com o equalizador e a reverberação que já existem,
      depois ajustáveis
- [x] **Filtros passa-altas e passa-baixas** com frequência ajustável (som abafado vindo do
      cômodo ao lado, voz de telefone ou de rádio comunicador)
- [x] **Eco / delay:** tempo, repetições e mistura
- [x] **Compressor / limitador** para nivelar o volume de jingles falados e ambientes
- [x] **Variação aleatória:** um tom ou volume um pouco diferente a cada reprodução, para
      sons repetidos como passos, aplausos ou portas
- [x] **Reprodução reversa**
- [x] **Distorção / bit crusher** (rádio antigo, alto-falante danificado, voz de robô)
- [x] **Mono e largura estéreo**, para verificar uma mixagem em um sistema mono
- [x] **Loop contínuo:** crossfade entre o fim e o início de um som em loop

---

## 1.6 — Lista de cues

Conduzir um show a partir de uma lista numerada que segue o roteiro, com um botão **GO**.
É assim que o som de teatro costuma ser operado.

- [x] **Lista de cues** por projeto: cues numerados («Q12 — o carteiro entra») com uma
      nota para o operador e a página ou a linha do roteiro
- [x] Um cue é um botão, um grupo (1.4) ou uma lista de ações (tocar, parar, fade,
      definir volume)
- [x] Grande botão **GO** e tecla (Espaço por padrão); mostra o cue atual e o
      próximo
- [x] **Encadeamento automático:** um cue pode começar sozinho quando o anterior termina, ou depois de
      um atraso
- [x] Mover o cursor para trás ou para a frente sem tocar; ir a um cue nos ensaios
- [x] **Fade geral:** abaixar tudo em um tempo escolhido, para um blackout ou um
      intervalo
- [x] Imprimir ou exportar a lista de cues (PDF) para o contrarregra
- [x] **Planilha:** importar e exportar a lista de cues como CSV
- [x] **Desfazer GO:** desfazer um GO disparado por engano
- [x] Controle MIDI e remoto de GO, voltar e fade geral

---

## 1.7 — Funções: só o que você precisa

Os estúdios de rádio e os teatros usam partes diferentes do programa. Um apresentador de rádio não tem
uso para a lista de cues, um contrarregra nenhum para a hora certa. Cada pessoa
deve ver só as funções com que trabalha.

- [x] Aba **Funções** nas configurações: um interruptor por parte (lista de cues, sons
      vinculados, stream, hora certa, jingles fixos, volume e efeitos, MIDI); uma parte oculta
      some da janela e nada se perde, os dados ficam no arquivo
- [x] Uma pergunta na primeira inicialização: mostrar tudo ou escolher as funções
- [x] Uma parte oculta também desativa os seus atalhos de teclado e ações MIDI, para que
      uma tecla nunca dispare algo que não pode ser visto
- [x] Uma parte oculta que ainda guarda dados (cues, grupos, jingles fixos) avisa na
      janela
- [x] A janela de configurações é dividida em abas (Funções, Áudio, Lista de cues, Exibição, Botões
      de jingle), e as opções de uma parte oculta ficam esmaecidas
- [x] Uma **tela** mais viva: contagem regressiva e relógio de sete segmentos, barra de progresso, tempo decorrido e
      total, número de sons no ar, o cue que o GO iniciaria em seguida e barras de
      espectro animadas
- [ ] Perfis prontos (rádio, teatro…), quando as pessoas que trabalham nesses meios tiverem dito o que
      ocultam; por enquanto cada um marca o que usa

---

## 1.8 — Segurança no espetáculo

Nada deve dar errado durante uma apresentação.

- [x] **Modo de espetáculo:** trava toda ação de edição (atribuir, excluir, mover, colar,
      configurações); só tocar continua possível; destravado por um toque longo ou um código
- [x] **Salvamento automático** após cada alteração, com histórico: desfazer / refazer
- [x] **Recuperação após falha:** reabrir o projeto como estava, com um relatório do que
      aconteceu
- [x] **Verificação pré-espetáculo:** um botão verifica se todos os sons do projeto existem
      e são decodificados, e se as saídas de áudio respondem
- [x] **Reconexão do dispositivo de áudio:** se uma placa de som USB desaparece e volta,
      a reprodução é retomada nela sem reiniciar o programa
- [x] **Pré-carregamento:** carregar um projeto inteiro na memória (um show costuma usar algumas
      dezenas de sons) para que nenhum acesso ao disco ocorra durante a reprodução
- [x] Aviso claro quando um som não pode tocar, sem parar os outros
- [x] **Configurações em uma pasta dedicada:** guardar as configurações do programa
      em uma pasta à sua escolha, por exemplo em um pen drive, compartilhada pela versão
      portátil do Windows e pelo AppImage do Linux

---

## 1.9 — Escuta e saídas

- [x] **Pré-escuta** em fones por uma segunda saída, sem enviar nada
      à plateia
- [x] **Várias saídas:** enviar cada botão, grupo ou cue a saídas ou canais escolhidos
      (casa, retornos, um alto-falante na coxia para um toque de telefone «de verdade»)
- [x] Medidor de nível por saída
- [x] Volume e limitador por saída
- [x] Se uma placa de som desaparece, os seus sons vão para a saída principal ou para uma placa
      de reserva
- [x] **Tocar / pausar o player do computador:** um botão que faz o mesmo que a tecla de
      mídia de um teclado, para pausar e retomar a música de outro programa

---

## 1.10 — Lista de cues avançada

- [x] **Pontos de loop** dentro de um som, com um número de repetições
- [x] **Saída do loop:** no GO, o loop em curso termina e o som continua
- [x] **Marcadores** em um som que disparam um cue
- [x] **Retomada no ensaio:** recomeçar de qualquer cue, com os ambientes que deveriam estar
      tocando naquele momento
- [x] **Lista de cues em tela cheia:** a deixa e as notas em letras grandes
- [x] **Playlist** em um botão, com crossfade entre os sons
- [x] **Sorteio** entre vários sons em um botão

---

## 1.11 — Uma nova interface

As janelas são reescritas com uma ferramenta mais moderna (Qt Quick) e com um novo visual. A
parte do programa que toca os sons não muda, e os projetos abrem como estão. Esta versão não
adiciona nenhum outro recurso: tudo o que a 1.10 faz precisa primeiro funcionar na nova
interface.

- [ ] **Visão Estúdio:** a grade de botões, as paletas em abas e a lista de cues ao lado. O
      programa abre nesta visão
- [ ] **Visão Espetáculo (F11, opcional):** a lista de cues em letras grandes, com um botão GO
      muito grande, os sons no ar e as notas, legível de longe e no escuro
- [ ] **Botões em relevo**, que afundam enquanto tocam, cada um com seu pequeno controle de
      volume vertical e seu cadeado
- [ ] O display verde de sete segmentos, as barras de espectro e o medidor de nível são
      mantidos
- [ ] Todas as janelas com o novo visual: forma de onda, efeitos, cues, projetos, saídas,
      configurações
- [ ] **Pronta para telas sensíveis ao toque:** alvos maiores, e todos os menus acessíveis sem
      clique direito
- [ ] Os atalhos de teclado, o MIDI, os idiomas, os temas claro e escuro e o modo de espetáculo
      são mantidos
- [ ] Uma versão beta, oferecida ao lado da interface atual antes de substituí-la

---

## 1.12 — Android

O próprio programa em um tablet e depois em um celular: o aparelho toca os sons, sem
computador.

- [ ] **Tablet:** a mesma interface, adaptada aos dedos
- [ ] **Celular:** um layout mais simples, com menos botões na tela
- [ ] Abrir no tablet um show preparado no computador, com todos os seus sons
- [ ] Os sons continuam com a tela apagada ou com outro aplicativo em primeiro plano
- [ ] Latência de início medida em vários aparelhos, com alto-falante, fones e placa de som USB
- [ ] Várias saídas e pré-escuta, quando o aparelho permitir

---

## 1.13 — Controle, controladores e compartilhamento

O programa envia comandos a softwares de luz e de vídeo e responde a mais controladores.

- [ ] **Envio de mensagens OSC e MIDI** a partir de um botão ou de um cue
- [ ] **Modelos prontos** para QLC+ (luz) e OBS (vídeo)
- [ ] **Stream Deck**, primeiro pelo Bitfocus Companion
- [ ] Controle **OSC**, para mesas de luz e controladores de show
- [ ] **Atalho de teclado por botão**
- [ ] Suporte a pedal USB (como teclado ou dispositivo MIDI)
- [ ] Retorno MIDI opcional para acender os pads de um controlador

### Compartilhamento

Um show preparado uma vez e levado a todos os computadores da equipe. Os sons são sempre
tocados a partir de uma cópia local.

- [ ] **Atualizar a partir de uma pasta compartilhada:** atualizar a cópia local de um projeto
      e seus sons a partir de uma pasta sincronizada por outro programa (Google Drive, Dropbox,
      Nextcloud) ou de um pen drive
- [ ] **WebDAV:** o mesmo a partir de um servidor WebDAV (Nextcloud, muitos discos de rede)
- [ ] **Importar um projeto de um endereço web**, para distribuir um show pronto

---

## 1.14 — Controle remoto e atores

Os sons podem ser disparados longe do computador: pelo operador, da coxia,
ou por um ator no palco (um toque de telefone, uma campainha, um tiro que deve coincidir
exatamente com o gesto).

### Controle remoto do operador

- [ ] **Controle remoto web:** uma página servida na rede local para conduzir o GO, os botões e
      o fade geral a partir de um celular ou tablet na coxia

### Disparos por atores

- [ ] **Página do ator:** uma página web de celular com um a quatro botões muito grandes, cada um
      vinculado a um som, grupo ou cue escolhido; utilizável sem olhar para a tela,
      com uma vibração quando o som começa
- [ ] **Controles remotos sem fio:** apresentadores Bluetooth e disparadores de câmera
      enviam toques de tecla; qualquer tecla que enviem pode ser vinculada a um som
      (veja os atalhos de teclado da 1.13), de modo que um controle escondido no bolso ou em um
      adereço vire um gatilho
- [ ] **Botões feitos em casa:** uma simples mensagem HTTP ou OSC (por exemplo de um botão Wi-Fi
      ESP32 embutido em um adereço) pode disparar um som
- [ ] **Segurança dos disparos por atores:**
  - cada gatilho só alcança os sons a que está vinculado, nunca o resto do show
  - o operador **arma** cada gatilho para a cena em que ele é necessário e vê
    quando ele dispara; um gatilho desarmado não faz nada
  - proteção contra toques duplos (tempo morto configurável)
  - os gatilhos continuam funcionando no modo de espetáculo, que só trava a edição
  - o acesso às páginas web é protegido por um código exibido na tela do operador

---

## 1.15 — Biblioteca de sons e rádio

Encontrar um som rapidamente e automatizar mais a transmissão.

- [ ] **Biblioteca de sons:** navegar pelas pastas de efeitos sonoros e ambientes, com
      etiquetas, favoritos e busca instantânea; arrastar um som para um botão; pré-escuta na
      saída de pré-escuta
- [ ] **Buscar sons no Freesound** e colocá-los em um botão, mantendo o nome do autor e a
      licença
- [ ] **Ficha de créditos:** o autor e a licença de cada som de um show, pronta para exportar
- [ ] **Programação por horário:** disparar qualquer botão nas horas e nos dias escolhidos
- [ ] **Ponto de emenda** em um som: o próximo começa um pouco antes do fim
- [ ] **Registro de transmissão**, pronto para exportar

---

## 1.16 — Imagens e vídeo simples

Uma única tela para o público, sem efeitos complexos.

- [ ] Mostrar uma imagem, um vídeo ou um texto em tela cheia em uma segunda tela
- [ ] Fade de entrada, de saída e para preto
- [ ] Início a partir de um botão ou de um cue, com o som enviado para a saída escolhida
- [ ] Uma tela preta em repouso, para que o público nunca veja a área de trabalho

---

## Em paralelo: desempenho e estabilidade

Estes itens são trabalhados junto com as versões acima.

- [ ] Prioridade de tempo real para a thread de áudio onde o sistema permitir
- [x] Registro de eventos e de quedas de áudio, fácil de anexar a um relatório de erro
- [ ] Testes automatizados estendidos aos novos recursos; testes executados em Linux e Windows
      a cada alteração
- [ ] Medir e reduzir a latência de início e o uso de memória com paletas grandes
- [ ] Pacotes: AUR, Flathub (um instalador para Windows e um arquivo Flatpak já são publicados
      a cada versão)
- [ ] macOS: testar em Macs de verdade e sair do beta, versão para Intel, assinatura pela Apple
      (a imagem de disco para Apple silicon já é gerada a cada versão, em beta)
- [ ] Um projeto de demonstração com sons livres

---

## Ideias para depois

Ainda não agendadas; sugestões são bem-vindas.

- Timecode (LTC / MIDI timecode) para acompanhar um vídeo ou um show de luz
- Vários operadores em um show (projeto compartilhado pela rede)
- Gravação da saída do programa
- **Pan e tom animados ao longo do tempo** (um carro passando, um avião, o efeito Doppler). Isso
  exige um editor de curvas ao longo do tempo, que ainda não existe
- **Painel lateral móvel**: um dock que também possa ficar no alto ou embaixo da janela
  (com um layout largo e baixo das suas abas) ou flutuar como uma janela própria, por exemplo em uma
  segunda tela. Seria preciso um jeito de achá-lo de novo e recolocá-lo, e a posição
  seria lembrada entre as execuções
- Entradas de microfone ao vivo e gravação em um botão
- Plugins de efeitos (LV2, VST3, CLAP)
- Som multicanal (5.1, 7.1)
- Síntese de voz, para anúncios provisórios
- Um segundo computador sincronizado, pronto para assumir
- Controle direto da luz (Art-Net, DMX)
- Várias telas, video mapping, NDI
- Cronômetro do show e foto anexada a um cue
- Comparação de duas versões de um projeto
- Modo quiz com botões de resposta
