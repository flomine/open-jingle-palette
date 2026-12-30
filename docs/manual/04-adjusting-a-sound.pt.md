<!-- Tradução de 04-adjusting-a-sound.md: manter os arquivos atualizados no mesmo commit. -->

# 4. Ajustar um som

[English](04-adjusting-a-sound.md) | [Français](04-adjusting-a-sound.fr.md) | [Español](04-adjusting-a-sound.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Tocar](03-playing.pt.md) · Próximo: [Paletas e jingles fixos](05-palettes-and-hot-jingles.pt.md)

Todas estas configurações pertencem a um botão e são salvas com a paleta.

## Volume e efeitos

Clique com o botão direito em um botão e escolha **Volume e efeitos…**:

![A janela de volume e efeitos](images/pt/effects.png)

O volume fica no alto da janela; os efeitos ficam em abas (*Timbre*, *Espaço*, *Dinâmica*, *Distorção*, *Pan e
fades*, *Velocidade*, *Reprodução*).

- **Predefinição** (sob o volume): *Telefone*, *Atrás de uma porta*, *Megafone*, *Catedral* ou
  *Sala pequena*. Uma predefinição substitui o equalizador, os filtros, o compressor, o limitador, a distorção, o bit
  crusher, a reverberação e o eco por ajustes prontos, que você pode então ajustar. O volume, o pan,
  os fades, a velocidade e as configurações de *Reprodução* são mantidos. **Cancel** desfaz.
- **Volume**: de −40 a +12 dB; 0 dB deixa o arquivo como está.
- Aba **Timbre**, **Equalizador**: sete bandas de 63 Hz a 16 kHz, ±12 dB cada. **Plano** as redefine.
- Aba **Pan e fades**:
  - *Pan* move o som para a esquerda ou para a direita (0 é o centro e deixa o
    som como está);
  - *Largura estéreo*: 100 % deixa o som como está, 0 % (*Mono*) mistura os dois lados, para
    verificar como o som é ouvido em um receptor mono, e até 200 % o alarga;
  - *Fade in* faz o som subir do silêncio quando começa, e *Fade out* faz com que ele
    caia até o silêncio antes do fim, de 0 a 30 segundos. Um som em loop só faz fade in
    na primeira vez e nunca faz fade out;
  - *Curva* é o formato dos fades: *Linear*, *Logarítmica* (rápida no início e depois
    lenta, próxima da maneira como o ouvido percebe) ou *Curva S* (lenta nas duas pontas).
- Aba **Timbre**, **Filtros**: um filtro *passa-altas* corta os sons graves (uma voz fina e distante,
  como a de um telefone ou de um rádio comunicador) e um filtro *passa-baixas* corta os sons agudos (um som
  abafado, como se viesse do cômodo ao lado). Cada um tem uma frequência (passa-altas: 20 Hz a 2 kHz,
  passa-baixas: 500 Hz a 20 kHz) e fica *Desligado* na ponta do seu controle. A inclinação é forte, 24 dB
  por oitava, e os dois podem ser usados juntos para manter só uma faixa.
- Aba **Dinâmica**, **Compressor**: ele abaixa o som quando passa do *Limiar*, o que
  nivela o volume de um jingle falado ou de um ambiente. *Proporção* é a intensidade (4:1 transforma
  4 dB acima do limiar em 1 dB), *Ataque* a rapidez com que o som é abaixado, *Liberação* a rapidez
  com que ele volta, e *Ganho de compensação* aumenta o som todo depois. Fica desligado quando o
  limiar está na ponta direita. Os dois canais são abaixados juntos, de modo que a imagem estéreo
  não se move.
- Aba **Dinâmica**, **Limitador**: nada passa do *Teto*. Ele age na hora, então nenhum pico
  passa, e é a última coisa da cadeia, depois da reverberação. Fica desligado na ponta
  direita.
- Aba **Distorção**, **Distorção**: o *Drive* (0 % a desliga) amplifica o som e o arredonda,
  como um amplificador saturado ou um alto-falante danificado.
- Aba **Distorção**, **Bit crusher**: *Profundidade de bits* e *Taxa de amostragem* deixam o som mais áspero, como
  um aparelho digital antigo ou uma voz de robô. Os dois ficam desligados na ponta direita. Ele vem antes do
  compressor na cadeia.
- Aba **Espaço**, **Reverberação**: *Quantidade* (0 % a desliga), *Tamanho da sala* e *Amortecimento*.
- Aba **Espaço**, **Eco**: *Quantidade* (0 % o desliga), *Tempo do eco* (20 ms a 1,5 s, o tempo
  entre o som e o seu eco) e *Repetições* (quanto de cada eco volta, até
  90 %: quanto mais, mais o eco dura). Cada eco é mais fraco que o anterior.
- Aba **Velocidade**:
  - *Tempo* deixa o som mais rápido ou mais lento sem mudar o seu tom;
  - *Tom* o deixa mais agudo ou mais grave, em semitons, sem mudar o seu tempo;
  - *Taxa* muda os dois juntos, como um toca-discos.

  As contagens regressivas mostram o tempo real de reprodução, velocidade incluída.
- Aba **Reprodução**, **Reverso**: toca o som do fim para o início. O som é mantido na
  memória enquanto toca, então isso funciona para arquivos de até 3 minutos, não para um stream. A
  mudança é ouvida na próxima reprodução.
- Aba **Reprodução**, **Loop contínuo**: o *Crossfade* mistura o fim de um som em loop com o seu
  início, de modo que a emenda não seja ouvida (útil para ambientes e trilhas musicais). Cada repetição fica
  mais curta pelo crossfade, que é limitado a um terço do som. Só age em um botão
  que faz loop, e fica desligado na ponta esquerda.
- Aba **Reprodução**, **Variação aleatória**: o *Tom* (até ± 3 semitons) e o *Volume* (até ± 6 dB)
  mudam de um valor aleatório a cada reprodução, de modo que um som repetido, como passos ou
  aplausos, não soe exatamente igual todas as vezes. Os dois ficam desligados na ponta esquerda.

As alterações são ouvidas imediatamente enquanto o som toca; as mudanças de velocidade levam cerca de um
segundo. **Tocar / Parar** toca o botão sem sair da janela. **Redefinir tudo**
volta ao som original, **Cancel** descarta as alterações, **OK** as mantém.

Com **Mostrar o volume de cada botão em % em vez de dB** (Configurações), o controle funciona em
porcentagem do nível original: 100 % é 0 dB, 50 % é cerca de −6 dB, até 400 %.

Os botões com um volume mostram **dB** (ou **%**), os botões com efeitos mostram **FX**.

## O editor de forma de onda

![O editor de forma de onda](images/pt/waveform.png)

**Forma de onda…** no menu do botão mostra o formato do som e permite definir
tudo a olho, em vez de digitar segundos:

- os marcadores de **início** (verde) e de **fim** (vermelho) cortam o começo e o fim: o que fica
  de fora aparece esmaecido. Arrastar o fim até o final do arquivo significa «tocar até o fim»;
- o marcador de **deslocamento** (amarelo, metade de baixo) define o atraso da primeira reprodução;
- os marcadores de **fade in** e **fade out** (azul, metade de cima) definem os fades, e a
  curva escolhida em *Volume e efeitos…* é desenhada sobre a forma de onda;
- a **roda** do mouse dá zoom em torno do ponteiro, **Shift + roda** rola, e os botões
  sob a forma de onda aumentam ou diminuem o zoom, mostram o som inteiro ou só a parte que é tocada.

Sob a forma de onda:

- **Repetir uma parte do som** adiciona duas marcas roxas. O que está entre elas é tocado quantas
  vezes você indicar, e depois o som continua. Com **0**, a parte se repete até que algo a
  termine: um cue ou um grupo com a ação *Terminar a parte repetida*, ou a mesma linha do menu do
  botão. A volta em curso é terminada antes, então a música não sai do compasso. Uma introdução
  pode durar o quanto os atores precisarem, e depois vem o final. A parte repetida toma o lugar
  do *Loop*;
- **Adicionar um marcador** põe um marcador onde o som está tocando. Dê a ele um tempo, um nome e
  o **cue disparado**: quando o som chega nele, esse cue da [lista de cues](14-cue-list.pt.md)
  começa sozinho. Um marcador sem cue é só uma referência.

*Tocar / Parar* para o som se ele estiver tocando; senão, toca o botão nos fones, se estiverem configurados
([capítulo 8](08-settings.pt.md)), ou na saída principal; cada alteração é ouvida na hora, e um
cursor branco acompanha a reprodução. *Cancel* restaura os valores anteriores. A forma de onda
só está disponível para arquivos locais.

## Posição inicial

**Posição inicial…** pula o começo do som: silêncio, uma contagem de entrada, uma introdução longa.
Digite o número de segundos. Enquanto o som toca, o menu também oferece
**Começar aqui**, que usa a posição atual.

Os loops voltam para a posição inicial, não para o começo do arquivo. O botão
mostra **CUE**.

## Posição final

**Posição final…** corta o fim do som: uma cauda longa, silêncio, um final indesejado.
Digite o número de segundos, contados a partir do começo do arquivo (0 toca até o
fim). Enquanto o som toca, o menu também oferece **Parar aqui**, que usa a
posição atual. Ela vale a partir da próxima vez que o som começar. Os loops também voltam
ao início quando chegam à posição final.

## Deslocamento

**Deslocamento…** inicia o som um pouco depois da sua posição inicial, só na primeira
vez. Ele é separado da posição inicial para que os loops continuem usando toda a região
aparada: a primeira reprodução começa depois do deslocamento e depois cada loop volta para a
posição inicial. Por exemplo, com uma posição inicial de 2 s e um deslocamento de 1 s, o
som começa em 3 s, e os loops voltam para 2 s.

## O controle de volume

Cada botão tem um controle de volume fino ao longo da sua borda direita, com um cadeado em cima.
Ele fica **travado** no início, para que um toque ou um movimento da roda sem querer nunca mude um
nível durante um show: um clique em um controle travado apenas toca o botão. **Clique com o botão direito
no controle** para destravá-lo (o cadeado se abre e a alça se acende), e depois arraste-o ou
use a roda do mouse sobre ele (meio decibel por clique); a linha marca 0 dB, o
nível original. Clique de novo com o botão direito para travá-lo. O controle altera o mesmo volume que
*Volume e efeitos…*. Ele pode ser ocultado nas configurações.

## Normalizar o nível

Os sons vêm de toda parte e raramente têm o mesmo volume. **Normalizar o nível** (no
menu do botão) leva o som a uma meta comum, medida como fazem as emissoras
(EBU R128, em LUFS), além do volume do próprio botão. Na primeira vez, o programa
mede o arquivo em segundo plano (a barra de status mostra o andamento) e guarda o
resultado na biblioteca, de modo que as próximas partidas são instantâneas. O botão mostra **LU** enquanto
está normalizado.

Para fazer isso em uma paleta inteira de uma vez, use **Normalizar a paleta** na aba
*Paletas*; clique de novo para desligar a normalização. A meta é definida nas configurações
(−23 LUFS por padrão, o padrão europeu de radiodifusão). Um arquivo silencioso, ou que
não pode ser lido, fica inalterado.

## Loop

**Loop** (no menu) toca o som de novo e de novo até ser parado: ideal para
ambientes e trilhas musicais. O botão mostra **⟳** e a tela mostra *LOOP*.

## Vários sons em um botão

![Os sons de um botão](images/pt/sound-list.png)

**Vários sons…** no menu do botão põe mais de um som no botão. Um toque:

- **toca todos, um depois do outro**: uma playlist, para a música antes do espetáculo ou durante o
  intervalo. O **crossfade** sobrepõe o fim de cada som e o começo do seguinte; em *Nenhum* eles
  se seguem sem buraco. Com *Loop*, a lista recomeça depois do último. O fade in e o fade out do
  botão são os da lista inteira;
- ou **toca um deles, sorteado**, nunca o mesmo duas vezes seguidas: passos, batidas na porta ou
  risadas que não parecem gravados. Com *Loop*, o som sorteado se repete.

O volume, os efeitos e as saídas do botão valem para todos os seus sons; o início, o fim, o
deslocamento, a parte repetida e os marcadores pertencem ao primeiro. *Normalizar o nível* mede
cada som. Um arquivo que falta ou não pode ser lido é pulado. O botão mostra **♫** (**?** para um
sorteio) com o número de sons, e a tela mostra o nome do que está tocando.

## Modo de reprodução

O **Modo de reprodução** dá ao botão um comportamento próprio, independentemente do que dizem os botões de modo principais:

![O menu de modo de reprodução](images/pt/play-mode-menu.png)

- **Seguir os botões principais** (padrão): a repetição automática e o toque para tocar decidem.
- **Apertar de novo para parar** (selo **PARAR**).
- **Apertar de novo para reiniciar** (selo **REP**).
- **Tocar enquanto pressionado** (selo **SEGURAR**): para um som que deve durar exatamente o tempo
  de um gesto.

**Continuar tocando (ignora toques e a mixagem automática)** (selo **MANTER**) protege um som: um
segundo toque não faz nada e a mixagem automática não faz fade out dele. Só **Parar** no seu menu,
**Parar tudo** ou o fim do som o param. Útil para um ambiente que deve sobreviver
aos efeitos tocados sobre ele.
