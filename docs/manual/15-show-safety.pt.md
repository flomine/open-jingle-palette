<!-- Tradução de 15-show-safety.md: manter os arquivos em dia no mesmo commit. -->

# 15. Segurança no espetáculo

[English](15-show-safety.md) | [Français](15-show-safety.fr.md) | [Español](15-show-safety.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [A lista de cues](14-cue-list.pt.md)

Nada deve dar errado durante uma apresentação. Este capítulo reúne o que o programa faz
para proteger um show.

## Salvamento automático, desfazer e backups

Cada alteração é salva na hora (no arquivo do projeto, se houver um aberto). Além disso:

- **Desfazer** e **Refazer** (botões da aba *Paletas*, **Ctrl+Z** e **Ctrl+Shift+Z**)
  voltam e avançam pelas alterações da sessão: atribuições, movimentos, volumes, grupos,
  cues… Alterações que se sucedem rápido, como arrastar um controle deslizante, formam um
  único passo. Abrir ou fechar um projeto inicia um histórico novo. Desfazer fica bloqueado
  no modo show.
- **Backups**: cerca de a cada cinco minutos, enquanto você trabalha, uma cópia datada das
  paletas é guardada (as últimas 40). **Backups…** abre a pasta deles; para recuperar um,
  use **Importar…** na aba *Paletas* e escolha o arquivo.

## Sons na memória

Com **Carregar os sons do projeto na memória** (configurações, ativado por padrão), o
programa decodifica em segundo plano todos os sons do projeto assim que ele é aberto,
começando pela paleta exibida; a barra de status mostra o andamento. Tocado a partir da
memória, um som não toca nem o disco nem o decodificador, de modo que um disco lento ou em
repouso, uma pasta de rede ou um computador ocupado não conseguem atrasar um jingle. Ele usa
cerca de 23 MB por minuto de som; o **limite de memória** (1 GB por padrão) o detém aí, e os
sons que não cabem continuam sendo tocados a partir do disco, como antes. Streams não podem
ser carregados. Um som alterado no disco é lido de novo.

## Verificação pré-show

Na aba *Projeto*, **Verificação pré-show…** abre todos os sons do projeto, lê o início de
cada um e informa o que está errado: um arquivo ausente ou danificado, uma posição inicial
além do fim do som, um grupo ou um cue que aponta para um botão que não existe mais, e uma
saída de áudio que não responde. Ela também cita as saídas usadas pelo projeto que não estão
configuradas neste computador ou cuja placa de som não está conectada. Streams não podem ser verificados antecipadamente. Faça-a
antes de ir ao ar.

Se mesmo assim um som não puder tocar durante o show (um grupo ou um cue o inicia), uma
mensagem na barra de status diz qual é, ela é gravada no registro e os outros sons seguem.

## Se a placa de som desaparecer

Se uma placa de som USB for desconectada (ou o cabo dela se soltar) durante um show, a barra
de status avisa e o programa tenta, a cada poucos segundos, abrir a saída de novo. Assim que
a placa volta, a reprodução é retomada nela **sem reiniciar o programa**; os sons que
tocavam são mantidos. O mesmo acontece quando a placa escolhida é conectada depois de o
programa ter iniciado em outra. Cada evento é gravado no registro.

Enquanto isso, o som não precisa parar: escolha uma **Reserva da saída principal** na aba *Saídas*
das [configurações](08-settings.pt.md#saídas) e ela assume; deixe **Reserva: principal** marcada
para que os sons de outra saída vão para a principal enquanto a placa dela estiver ausente.

## Depois de uma falha

Enquanto roda, o programa mantém um arquivo marcador. Se o programa for encerrado à força,
o computador ficar sem energia ou houver uma falha, o marcador continua lá na próxima
inicialização, e o programa:

- reabre o projeto que estava aberto, na paleta que era exibida, com o cursor da lista de
  cues onde estava e o modo show ainda ativado, se estava;
- guarda uma cópia dos seus arquivos como a falha os deixou (pasta de **Backups…**, arquivos
  chamados *after-crash-…*);
- conta o que aconteceu, com os últimos eventos do **registro**. O registro é o arquivo de
  texto `openjp.log` na pasta de dados do programa; anexe-o a um relatório de erro.

## Modo show

O **modo show** (botão da barra inferior) bloqueia toda ação de edição: atribuir sons,
apagar, mover e colar botões, editar as paletas, os grupos e os cues, as configurações e os
comandos do projeto. Só resta possível tocar: os botões, as paletas, GO, *Fade geral*,
*Parar tudo*, MIDI. Os controles de volume dos botões continuam bloqueados.

- Clique no botão para entrar no modo show. Ele fica vermelho.
- Para sair, **mantenha o botão pressionado por dois segundos** ou, se você definiu um
  **código de desbloqueio** nas configurações, clique nele e digite o código.
- O modo show é lembrado: se o programa for reiniciado no meio de um show, ele volta
  bloqueado.
