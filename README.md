# TTS V2 — Time Triggered System bare metal (Arduino UNO / ATmega328P)

Desafio da disciplina de Sistemas Embarcados (UFES), baseado na Aula 13
(*Sistemas gatilhados por eventos e por tempo*) e no kernel
`tt_tasks-v2.c` do Prof. Hans Schneebeli.

Os arquivos originais fornecidos na disciplina (`main.c` do EFM32,
`tt_tasks.c`, `tt_tasks.h` e `tt_tasks-v2.c`) não fazem parte deste
repositório. Este README cita esses arquivos para explicar o que foi
alterado.

**Autores:** Leonardo Rezende (2024102899) e Leonardo Roxo (2024101213)

---

## 1. Objetivo

Executar **5 tarefas periódicas** com um escalonador *time-triggered*
cooperativo, em **bare metal** (acesso direto a registradores, **nenhuma
biblioteca do Arduino**), simulado no **Wokwi**.

| Tarefa           | Período | Delay | Ação                                          |
|------------------|--------:|------:|-----------------------------------------------|
| `DisplayCounter` | 1000 ms |     0 | Display de 7 segmentos conta de 0 a 9 e volta |
| `Blinker1`       |  300 ms |     1 | Inverte o LED1 (D12)                          |
| `Blinker2`       |  700 ms |     2 | Inverte o LED2 (D13)                          |
| `ADCReader`      |  100 ms |     3 | Lê o ADC canal 0 (A0, potenciômetro)          |
| `SerialSender`   |  500 ms |     4 | Envia `ADC = <valor>` pela serial (9600 8N1)  |

Os períodos dos LEDs (300 ms e 700 ms) são arbitrários, como pedido.

---

## 2. Hardware (Wokwi / Arduino UNO)

| Sinal              | Pino ATmega328P | Pino Arduino |
|--------------------|-----------------|--------------|
| Segmentos a..f (+ 220 Ω cada) | PD2..PD7 | D2..D7       |
| Segmento g (+ 220 Ω) | PB0           | D8           |
| Comum do display   | —               | GND (catodo comum) |
| LED1 (+ 220 Ω)     | PB4             | D12          |
| LED2 (+ 220 Ω)     | PB5             | D13 (também o LED da placa) |
| Potenciômetro (SIG)| PC0 / ADC0      | A0           |
| Serial TX          | PD1 / TXD       | D1           |

O circuito completo está em `diagram.json`.

Todos os segmentos e LEDs têm um resistor de 220 Ω em série. No Wokwi não
faz diferença, mas numa placa real, sem resistor, cada segmento puxaria
corrente acima do limite de 20 mA por pino do ATmega328P.

---

## 3. Estrutura dos arquivos

| Arquivo                  | Conteúdo |
|--------------------------|----------|
| `main.c`                 | Aplicação: as 5 tarefas, `SysTick_Handler` e `main` |
| `tt_tasks.c/.h`          | Kernel TTE (versão corrigida e portada do `tt_tasks-v2.c`) |
| `systick.c/.h`           | Emulação do `SysTick_Config` da CMSIS usando o Timer1 |
| `led.c/.h`               | HAL dos LEDs (mesma interface do `led.h` do EFM32) |
| `seg7.c/.h`              | HAL do display de 7 segmentos |
| `adc.c/.h`               | HAL do ADC (10 bits, referência AVcc) |
| `uart.c/.h`              | UART de transmissão com buffer circular e interrupção |
| `sketch.ino`             | Vazio de propósito (o Wokwi exige um `.ino`) |
| `diagram.json`           | Circuito do Wokwi |
| `Makefile`               | Compilação local e testes (não usado pelo Wokwi web) |
| `wokwi.toml`             | Configuração do `wokwi-cli` (não usada pelo Wokwi web) |
| `test/sim_harness.c`     | Teste automático no simulador simavr |
| `test/diagram_test.json` | Circuito de teste: o mesmo de `diagram.json` + analisador lógico |
| `test/wokwi_scenario.yaml` | Cenário do `wokwi-cli`: gira o potenciômetro e confere a serial |
| `test/vcd_check.py`      | Mede os períodos no VCD gravado pelo analisador lógico do Wokwi |

Os arquivos de `test/`, o `Makefile` e o `wokwi.toml` não vão para o
projeto no site do Wokwi.

---

## 4. Decisões de projeto

### 4.1 Alvo: Arduino UNO bare metal
- "Sem biblioteca do Arduino" + Wokwi → ATmega328P a 16 MHz.
- Só são usados os headers do compilador/avr-libc (`avr/io.h`,
  `avr/interrupt.h`, `stdint.h`). Não se usa `pinMode`, `digitalWrite`,
  `analogRead`, `Serial`, `millis`, `delay`, etc.
- O `main()` fica em `main.c`. Como ele já está definido, o linker não traz
  o `main.cpp` do core do Arduino, e com ele também não vêm `init()`,
  `setup()` e `loop()`. Por isso o `sketch.ino` não tem código.

### 4.2 Estilo de código
O código segue o estilo dos arquivos do professor:
- Comentários Doxygen (`@file`, `@brief`, `@note`, `@author`, `///<`,
  `///@{ ///@}`), em inglês.
- Funções de API no formato `Modulo_Verbo` (`Task_Add`, `LED_Toggle`,
  `SEG7_Write`, `UART_SendString`), macros em `UPPER_SNAKE`.
- Variáveis locais declaradas na coluna 0, corpo com 4 espaços, tipo de
  retorno em linha separada nos módulos, `if( x )`.
- Riscos de concorrência documentados com `@note` onde existem.

### 4.3 Kernel (`tt_tasks.c`)
Base: `tt_tasks-v2.c`. A ISR só incrementa `task_tickcounter`. O
`Task_Dispatch`, chamado no laço principal, consome os ticks pendentes e
decrementa o `delay` de cada tarefa. Se as tarefas atrasarem, os ticks
pendentes são processados em sequência, e nenhum é perdido.

A v1 (`tt_tasks.c` original) **não** foi usada: o `run++` dentro da ISR
gera um risco de concorrência com o `run--` no dispatcher, e ela nem compila
com o `tt_tasks.h` fornecido.

Semântica de `Task_Add(task, period, delay)`:
- A tarefa roda `delay+1`, `delay+1+period`, `delay+1+2*period`, ...
  ticks depois de ser adicionada.
- Os ticks são numerados a partir de 1, que é a primeira interrupção do
  timer. Por isso, uma tarefa adicionada antes de o timer começar, com
  `delay = 0`, roda no tick 1 (1 ms).
- `period = 0` significa execução única.

**Tarefas que mexem na tabela durante o dispatch.** Uma tarefa pode se
apagar ou adicionar outras. O kernel guarda qual posição está rodando
(`dispatchindex`) e se ela foi alterada (`dispatchchanged`):
- **A tarefa se apaga:** se ela chama `Task_Delete` na própria posição,
  talvez com um `Task_Add` que reutilize essa posição, o dispatcher não
  recarrega nem apaga a posição quando a tarefa termina. No
  `tt_tasks-v2.c` original, a tarefa nova seria apagada ou teria o `delay`
  sobrescrito.
- **A tarefa adiciona outra numa posição posterior:** o dispatcher passa por
  ela ainda no mesmo tick. Para compensar, `Task_Add` soma 1 ao `delay`.
  Assim a tarefa nova roda `delay+1` ticks depois, em qualquer posição. No
  original, ela rodava um tick antes quando ficava depois da tarefa que a
  criou.

> Atenção: a ordem dos argumentos é **(função, período, delay)**, diferente
> do `SCH_Add_Task(função, DELAY, PERIOD)` do Pont mostrado nos slides.

### 4.4 Bugs do `tt_tasks-v2.c` corrigidos

**Obrigatórios** (sem eles o sistema falha ou não cumpre o desafio):

| # | Bug | Consequência | Correção |
|---|-----|--------------|----------|
| 1 | `dispatch` não inicializada | Sem tick pendente, o `while(dispatch)` lê lixo (comportamento indefinido) | `uint32_t dispatch = 0;` |
| 2 | `cpsie i` / `cpsid i` (instruções ARM) | Não compila no AVR | `sei` / `cli`, mantendo os nomes `__enable_irq` / `__disable_irq` |
| 3 | Recarga `delay = period` | Intervalo real de `period+1` ticks (display a cada 1001 ms) | `delay = period-1` (o tick atual já conta) |
| 4 | `Task_Add` ignorava `delay` | Impossível defasar as tarefas | `taskinfo[n].delay = delay` |
| 5 | `tt_tasks.h` usa `uint32_t` sem `<stdint.h>` | Erro de compilação dependendo da ordem dos includes | `#include <stdint.h>` no header |

**Robustez:**
- `Task_Add` retornava `1` com a tabela cheia, o que se confunde com o índice
  válido 1. Agora retorna `TASK_ERROR`.
- `Task_Delete` não zerava o `delay`, então uma entrada reutilizada herdava o
  valor antigo.
- `Task_Delete` e `Task_ModifyPeriod` agora checam o índice e devolvem
  `TASK_ERROR` se ele for inválido. Antes, passar o `TASK_ERROR` de um
  `Task_Add` que falhou escrevia fora da tabela e corrompia a RAM.
- Uma tarefa pode se apagar e adicionar outras durante o dispatch sem
  corromper a agenda (ver 4.3).
- `Task_ModifyPeriod` foi declarada no header.
- O nome da guarda do header (`TT_TASKS_H`) e o `@file` agora batem com o
  nome do arquivo.

### 4.5 Seção crítica no AVR
`task_tickcounter` tem 4 bytes e o AVR é de 8 bits: ler, testar e
decrementar esse contador leva várias instruções. Por isso o
`Task_Dispatch` faz isso com as interrupções desabilitadas. O incremento na
ISR é seguro porque o AVR não aninha interrupções.

As outras variáveis compartilhadas (`adcvalue`, os PORTs do display e dos
LEDs) só são acessadas **por tarefas**. Como o kernel é cooperativo, uma
tarefa nunca interrompe outra, e não há risco de concorrência nem
necessidade de `volatile`.

### 4.6 Base de tempo: `systick.c` (Timer1)
- Imita a CMSIS: `SysTick_Config(SystemCoreClock/DIVIDER)` configura uma
  interrupção a cada 16000 ciclos (1 ms), e a ISR chama o `SysTick_Handler()`
  definido em `main.c`. Assim o `main.c` mantém a mesma estrutura do
  original.
- Usa o Timer1 em modo CTC (`OCR1A = 15999`, prescaler 1), o que dá um
  período **exato** de 1 ms. O Timer0 é evitado porque o core do Arduino o
  usa para o `millis()`.
- `SysTick_Config` escolhe automaticamente o menor prescaler que funcione e
  habilita as interrupções (`sei`).
- `SysTick_Config` devolve erro (1) quando `ticks`:
  - é menor que 1000 ciclos (com `ticks = 1` a ISR rodaria a cada ciclo e
    travaria a CPU);
  - é maior que 1024 × 65536;
  - não é múltiplo do prescaler escolhido (o período não seria exato).

### 4.7 Toda tarefa termina em menos de 1 tick
É um requisito do escalonador cooperativo (slides: "a tarefa é executada
até a conclusão").
- **ADC:** a conversão leva 13 ciclos do ADC a 125 kHz, cerca de 104 µs.
  Esperar por ela (polling) é aceitável.
- **Serial:** uma linha tem até 12 caracteres (`ADC = 1023\r\n`). Com 10
  bits por caractere a 9600 bps, ela leva 12,5 ms, ou seja, 12,5 ticks.
  Por isso a tarefa **não espera** a transmissão: ela só grava os
  caracteres num buffer circular de 64 bytes, e a interrupção `USART_UDRE`
  envia um byte por vez. `txhead` só é escrito pelas tarefas e `txtail` só
  pela ISR, ambos com 1 byte, então são atômicos. Se o buffer encher, os
  caracteres são descartados, nunca bloqueiam.
- **Tamanho do buffer (`UART_TXBUFSIZE`, em `uart.h`):** é verificado na
  compilação com `#error`.
  - Precisa ser potência de 2, por causa da máscara dos índices.
  - Precisa estar entre 2 e 256, porque os índices têm 1 byte.
  - Precisa caber uma mensagem inteira (`main.c`), senão nenhuma linha
    seria enviada.

  Com isso, os valores válidos são 16, 32, 64, 128 e 256.
- **Mensagem inteira ou nada:** `SerialSender` só envia se
  `UART_GetFree()` mostrar espaço para a linha completa (12 caracteres).
  Caso contrário, pula a mensagem. Assim nunca sai uma linha cortada
  misturada com a seguinte.
- **LEDs:** escrever 1 em `PINB` inverte o bit em uma única instrução, sem
  ler-modificar-escrever.

### 4.8 Delays para evitar acúmulo de tarefas
As tarefas usam delays de 0 a 4 ticks, então nunca disparam no mesmo tick.
Além disso, `SerialSender` (delay 4) roda 1 ms depois de `ADCReader`
(delay 3) e sempre envia uma leitura acabada de fazer.

### 4.9 Interrupção da UART compatível com o Wokwi
Na primeira versão, a ISR `USART_UDRE` era chamada mais uma vez depois do
último byte, encontrava o buffer vazio e só desligava a `UDRIE0`, sem
escrever em `UDR0`.
- **No ATmega328P real isso está correto:** a flag `UDRE` só é limpa ao
  escrever em `UDR0`.
- **No simulador AVR do Wokwi (avr8js), não funciona:** atender a
  interrupção também limpa a flag `UDRE`. Ela ficava zerada para sempre, e a
  serial parou depois da primeira linha. O kernel, o display e os LEDs
  continuavam normais.

Correção, igual à estratégia do `HardwareSerial` do Arduino:
- a ISR **sempre** escreve um byte e desliga a `UDRIE0` no mesmo
  atendimento em que o buffer esvazia;
- em `UART_SendChar`, o avanço de `txhead` e o `UCSR0B |= UDRIE0` ficam
  numa seção crítica (salvando e restaurando o `SREG`).

Assim a ISR nunca é chamada com o buffer vazio. Isso também elimina o
ler-modificar-escrever concorrente em `UCSR0B` entre a tarefa e a ISR. O
comportamento no hardware real não muda.

### 4.10 Tratamento de erros na inicialização
O `main` confere o retorno de todos os `Task_Add` e do `SysTick_Config`. Se
algum falhar, chama `Error_Halt`, que:
- acende os dois LEDs;
- mostra `-` no display;
- envia `TTS V2 error: <motivo>` pela serial;
- fica parado.

Sem isso, uma falha deixaria a placa aparentemente morta, sem nenhum
diagnóstico.

As mensagens de erro custam cerca de 54 B de RAM, porque no AVR os textos
constantes são copiados para a RAM. Se a memória apertar, dá para movê-los
para a flash com `PROGMEM`.

---

## 5. Como rodar no Wokwi

1. Em <https://wokwi.com>, crie um projeto **Arduino Uno**.
2. Substitua o conteúdo de `sketch.ino` e `diagram.json` pelos deste
   repositório.
3. Crie abas novas (menu ▾ → *New file*) com os arquivos `main.c`,
   `tt_tasks.c`, `tt_tasks.h`, `systick.c`, `systick.h`, `led.c`, `led.h`,
   `seg7.c`, `seg7.h`, `adc.c`, `adc.h`, `uart.c` e `uart.h`.
4. Inicie a simulação. O display conta 0..9, os LEDs piscam, e o Serial
   Monitor mostra `ADC = <valor>` a cada 0,5 s. Gire o potenciômetro para
   ver o valor mudar (0 a 1023).

Não envie o `Makefile`, o `wokwi.toml` nem a pasta `test/` para o Wokwi.

---

## 6. Compilação e testes locais

### 6.1 Ferramentas (instaladas sem root)

| Ferramenta | Versão | Onde | Como instalar |
|------------|--------|------|---------------|
| avr-gcc, avr-libc, simavr | 7.3.0 / 2.0.0 / 1.6 | `~/.local/opt/avr` | pacotes do Ubuntu extraídos (abaixo) |
| arduino-cli + core `arduino:avr` | 1.1.1 / 1.8.8 | `~/.local/opt/arduino-cli`, `~/.arduino15` | binário oficial do GitHub (abaixo) |
| wokwi-cli | 0.29.1 | `~/.wokwi/bin` | instalador oficial do Wokwi; precisa de `WOKWI_CLI_TOKEN` |

```bash
# avr-gcc + simavr (pacotes do Ubuntu, sem sudo)
apt-get download gcc-avr binutils-avr avr-libc simavr libsimavr2 libsimavrparts1 libsimavr-dev
for f in *.deb; do dpkg -x "$f" ~/.local/opt/avr; done

# arduino-cli
curl -sSL -o acli.tgz https://github.com/arduino/arduino-cli/releases/download/v1.1.1/arduino-cli_1.1.1_Linux_64bit.tar.gz
tar xzf acli.tgz arduino-cli
mkdir -p ~/.local/opt/arduino-cli && mv arduino-cli ~/.local/opt/arduino-cli/
~/.local/opt/arduino-cli/arduino-cli core update-index
~/.local/opt/arduino-cli/arduino-cli core install arduino:avr
```

### 6.2 Alvos do Makefile

```bash
make                # build/tts.elf e build/tts.hex (avr-gcc)
make size           # uso de memória
make sim            # roda no simavr e verifica os tempos
make arduino        # compila com arduino-cli, como o site do Wokwi
make wokwi          # roda o binário do avr-gcc no Wokwi e verifica os tempos
make wokwi-arduino  # roda o binário do arduino-cli no Wokwi e verifica os tempos
make test           # sim + wokwi + wokwi-arduino
```

Todos retornam 0 se as verificações passarem.

O caminho da libsimavr é configurável. O padrão é o dos pacotes
Debian/Ubuntu, `lib/<multiarch>`, detectado com `gcc -print-multiarch`.
Para um simavr compilado do fonte:

```bash
make sim SIMAVR_LIB=/usr/local/lib SIMAVR_INC=/usr/local/include/simavr LIBELF=-lelf
```

### 6.3 Como os testes funcionam
- **simavr (`test/sim_harness.c`):** roda o firmware num ATmega328P
  simulado a 16 MHz. Mede as trocas dos pinos, as conversões do ADC e as
  linhas da serial e simula o potenciômetro (1000 mV e, a partir de 2,6 s,
  3300 mV). Confere os intervalos e também o **valor** de cada linha
  `ADC = …`: 204 antes da mudança e 675 depois, com tolerância de ±2.
  Logo após a mudança, por um período do ADC mais um da serial, aceita
  qualquer um dos dois. Se nenhuma linha chegar, o teste falha.
- **Wokwi (`wokwi-cli`):** usa o circuito `test/diagram_test.json`, que é o
  de entrega mais um analisador lógico nos pinos dos LEDs, nos segmentos
  a, e, g e no TX. A combinação a/e/g muda em todas as transições 0→…→9→0.
  O cenário `test/wokwi_scenario.yaml` gira o potenciômetro para 0, 1 e 0,5
  e espera `ADC = 0`, `ADC = 1023` e `ADC = 51x` na serial. Depois,
  `test/vcd_check.py` lê o `$timescale` do VCD e mede os períodos dos LEDs,
  do display e do início de cada mensagem serial. Se faltar algum canal no
  VCD, ele mostra FAIL com o nome do canal.
- Cada alvo do Wokwi grava arquivos próprios (`build/wokwi_gcc.*` e
  `build/wokwi_arduino.*`), então `make -j test` é seguro.
- **arduino-cli:** confirma que o `main()` de `main.c` substitui o do core
  do Arduino. No binário, `main` é o nosso, e os vetores do Timer0 (`millis`)
  e da recepção serial ficam no tratador padrão: nada do core é ligado.

---

## 7. Resultados dos testes

Data: 04/12/2026

### 7.1 Compilação

| Build | Warnings nos nossos arquivos | Flash | RAM |
|-------|------------------------------|-------|-----|
| avr-gcc 7.3.0 `-Os -Wall -Wextra -pedantic` | 0 | 2548 B (7,8 %) | 282 B (13,8 %) |
| arduino-cli 1.1.1, `arduino:avr:uno` 1.8.8, `--warnings all` | 0 | 1896 B (5 %) | 244 B (11 %) |

O build do arduino-cli é menor porque usa `-flto` e `-ffunction-sections`.

### 7.2 Simulação de 11,1 s no simavr

| Verificação        | Ocorrências | Fora do intervalo esperado |
|--------------------|------------:|---------------------------:|
| Display (1000 ms, sequência 0..9..0) | 12 | 0 |
| LED1 (300 ms)      | 37  | 0 |
| LED2 (700 ms)      | 16  | 0 |
| ADC (100 ms)       | 111 | 0 |
| Serial (500 ms)    | 22  | 0 |
| Valor das leituras na serial (204, depois 675, ±2) | 23 | 0 |

Os valores esperados vêm da fórmula V × 1024 / 5000: 1000 mV dá 204 e
3300 mV dá 675.

Para confirmar que a checagem de valores detecta erros, compilamos uma
cópia do firmware que lê o canal errado (A1, em 0 V). O teste acusou
`unexpected reading "ADC = 0"` e saiu com código 2.

Tolerâncias: ±0,05 ms para LEDs e ADC; ±0,5 ms para display (amostrado a
cada 0,25 ms) e serial.

A primeira linha `ADC =` da serial não é verificada: ela espera no buffer
atrás da mensagem `TTS V2 started`. A tarefa rodou na hora certa; só a
transmissão terminou mais tarde.

### 7.3 Wokwi (`wokwi-cli` 0.29.1, cerca de 10 s simulados, medido no VCD)

Resultados para os dois binários (avr-gcc e arduino-cli). Coluna "Pior
erro" é o pior desvio do período nas duas execuções.

| Sinal | Período | Intervalos | Pior erro | Fora da tolerância (±0,05 ms) |
|-------|--------:|-----------:|----------:|------------------------------:|
| LED1 | 300 ms | 33 | 2,6 µs | 0 |
| LED2 | 700 ms | 14 | 3,4 µs | 0 |
| Display | 1000 ms | 10 | 2,5 µs | 0 |
| Início da mensagem serial | 500 ms | 18–19 | 3,3 µs | 0 |

O cenário do potenciômetro passou: posição 0 dá `ADC = 0`, posição 1 dá
`ADC = 1023`, e posição 0,5 dá `ADC = 512`.

### 7.4 Caminhos de erro
- **Índices inválidos (teste no host com AddressSanitizer):** `Task_Add`
  com a tabela cheia, `Task_Delete(TASK_ERROR)`, `Task_Delete(10)` e
  `Task_ModifyPeriod(TASK_ERROR, …)` devolvem `TASK_ERROR`, sem acesso fora
  da tabela.
- **Tabela cheia no firmware (simavr, compilado com `-DTASK_MAXCNT=4`):**
  os dois LEDs acendem, o display mostra `-`, e a serial envia
  `TTS V2 error: task table full`.
- **Tarefas que mexem na tabela durante o dispatch (teste no host com
  AddressSanitizer):**
  - Uma tarefa se apaga e adiciona uma tarefa única com `delay = 50`. A
    nova tarefa reutiliza a posição e roda 51 ticks depois, sem ser apagada.
  - Uma tarefa adiciona outra com `delay = 5` numa posição posterior ou
    anterior. A nova tarefa roda 6 ticks depois nos dois casos.
  - Contra o kernel anterior, o mesmo teste falha: a tarefa nova é apagada,
    e a adicionada numa posição posterior roda com 5 ticks em vez de 6.
- **`UART_TXBUFSIZE` inválido:** 512 e 48 dão erro de compilação (não são
  potência de 2 entre 2 e 256), e 8 também (não cabe uma mensagem). 16 e
  256 compilam.
- **Ferramentas de teste:** `sim_harness` sem argumentos mostra como usar
  e sai com 1. `vcd_check.py` com canais faltando mostra FAIL e sai com 1.

### 7.5 Revisões de código e de segurança
- **Revisão de código (2 rodadas):** todos os achados foram corrigidos (ver
  o histórico de mudanças).
- **Revisão de segurança (`/security-review` na branch `tts-v2`):** nenhuma
  vulnerabilidade encontrada.
  - O firmware não recebe dados externos: a UART só transmite, e a única
    entrada é a leitura do ADC.
  - Todo acesso a vetores é limitado.
  - As ferramentas de teste só leem arquivos gerados localmente.
  - Nenhum segredo está no repositório; o token do Wokwi vem da variável de
    ambiente.

### 7.6 Ainda não verificado
- **Hardware real** (Arduino UNO físico).
- **Execução no editor web wokwi.com** colando os arquivos. O build do
  arduino-cli testado acima é o mesmo processo que o site usa.

---

## 8. Histórico de mudanças

| Data       | Mudança |
|------------|---------|
| 04/12/2026 | Versão inicial: kernel TTE v2 corrigido e portado para AVR; drivers de LED, display, ADC, UART e SysTick (Timer1); 5 tarefas; circuito Wokwi. |
| 04/12/2026 | Compilação com avr-gcc, `Makefile`, teste automático no simavr (`test/sim_harness.c`) e este README. |
| 04/12/2026 | Primeira execução no Wokwi: a serial parava depois da primeira linha (seção 4.9). `uart.c` corrigido: a ISR sempre escreve `UDR0`, e a habilitação da `UDRIE0` ficou numa seção crítica. Novos testes: build com arduino-cli, `wokwi-cli` com cenário do potenciômetro e medição de tempos por VCD (`make test`). |
| 04/12/2026 | Correções da revisão de código: checagem de índice em `Task_Delete` e `Task_ModifyPeriod`; resistores de 220 Ω nos segmentos; documentação do agendamento (`delay+1`); `Error_Halt` na inicialização; validação de `ticks` no `SysTick_Config`; comentário sobre a ordem das escritas em `Task_Add`; `UART_GetFree` e envio da mensagem inteira ou nada; saídas separadas por alvo no Makefile (`make -j`); `vcd_check.py` lê o `$timescale`. |
| 04/12/2026 | Repositório git criado (público no GitHub). O projeto saiu de `TTS_V2/` e foi para a raiz; os arquivos originais da disciplina foram removidos; `.gitignore` adicionado. |
| 04/12/2026 | Revisão de segurança: nenhuma vulnerabilidade. Segunda revisão de código: kernel com `dispatchindex`/`dispatchchanged` (uma tarefa que se apaga não tem a posição reutilizada recarregada ou apagada; uma tarefa adicionada durante o dispatch roda `delay+1` ticks depois em qualquer posição); `UART_TXBUFSIZE` movido para `uart.h` e verificado com `#error`; tamanho da mensagem corrigido (12 caracteres, 12,5 ms); `sim_harness` confere os valores do ADC e checa `argc`; `vcd_check.py` mostra FAIL quando falta um canal; Makefile com `SIMAVR_LIB`/`SIMAVR_INC`/`LIBELF` configuráveis. |
