<!-- Tradução de 06-time-announce-and-streams.md: manter os arquivos atualizados no mesmo commit. -->

# 6. Hora certa e streams

[English](06-time-announce-and-streams.md) | [Français](06-time-announce-and-streams.fr.md) | [Español](06-time-announce-and-streams.es.md) | Português (Brasil) · [Sumário](README.pt.md) · Anterior: [Paletas e jingles fixos](05-palettes-and-hot-jingles.pt.md) · Próximo: [Controle MIDI](07-midi.pt.md)

> As abas **Hora** e **Stream** podem ser ocultadas: se uma estiver faltando, marque-a de novo em **Configurações → Funções** (veja o [capítulo 8](08-settings.pt.md)).

## Hora certa

A hora certa toca um sinal horário em um momento preciso, por exemplo os seis bipes
antes do noticiário na hora cheia, seguido opcionalmente de um jingle.

![A aba Hora](images/pt/tab-time.png)

Na aba **Hora**:

1. **Sinal no minuto:segundo**: quando o sinal começa, a cada hora. Com os bipes
   integrados, mantenha *59:55*: o bipe longo cai exatamente na hora cheia.
2. **Sinal horário**: **Integrado** (seis bipes) ou **Escolher…** qualquer som.
3. **Jingle depois do sinal** (opcional): clique em **Escolher um botão** (tecla **C**) e depois no
   botão do jingle. **Nenhum** o remove. **Atraso do jingle** define quantos segundos
   depois do início do sinal ele começa.
4. **Repetir a cada hora**: caso contrário, a hora certa toca uma vez.
5. **Fade out do stream**: faz fade out do stream de rede quando o sinal começa.

Depois clique em **Hora certa** (tecla **N**): ele fica azul e mostra *Pronto para* a hora
do próximo sinal. A tela também a mostra. Clique de novo para cancelar.

Se o computador estava em repouso na hora prevista, o sinal não é tocado com atraso: o
programa espera a hora seguinte.

## Streams de rede

A aba **Stream** toca uma rádio da internet ou qualquer stream de áudio (HTTP, HTTPS, Icecast,
Shoutcast…).

![A aba Stream](images/pt/tab-stream.png)

Digite ou cole o endereço (a tecla **L** vai ao campo) e clique em **Tocar o stream**.
O status abaixo mostra *Conectando…*, *Tocando* ou o motivo de uma falha. Os últimos
endereços usados ficam guardados na lista.

O stream não é parado por **Parar tudo**, e a mixagem automática não faz fade out dele: ele foi feito
para rodar em segundo plano, por exemplo para retransmitir um programa de rede entre os seus próprios
jingles.
