/* ─────────────────────────────────────────────────────────
   SuinoTech — SKETCH DE TESTE COM 3 BOTÕES
   (use enquanto os sensores IR de barreira não chegam)

   PARA QUE SERVE
   ---------------
   Testar, de ponta a ponta, o caminho
       Arduino → cabo USB → navegador (Web Serial) → servidor → site
   apertando botões no lugar dos sensores. Cada aperto gera
   exatamente a MESMA linha JSON que o firmware definitivo
   (arduino_uno_serial.ino) envia, então o site não percebe
   diferença:
       {"baia":"A","evento":"entrada"}
       {"baia":"A","evento":"saida"}

   OS 3 BOTÕES
   ------------
     Botão 1 (D2) → registra uma ENTRADA na baia selecionada
     Botão 2 (D3) → registra uma SAÍDA   na baia selecionada
     Botão 3 (D4) → troca a baia selecionada: A → B → C → D → A
                    (o buzzer apita e os LEDs piscam 1x para A,
                     2x para B, 3x para C e 4x para D)
   Ao ligar, a baia selecionada é a A.

   LEDs E BUZZER (todos opcionais)
   --------------------------------
     LED verde     → D12 (acende a cada ENTRADA)
     LED vermelho  → D13 (acende a cada SAÍDA; é o mesmo pino do
                          LED "L" da própria placa)
     Buzzer        → D11 (bipe agudo na entrada, grave na saída)
   Cada LED precisa de um resistor de 220 Ω em série.

   LIGAÇÃO DE CADA BOTÃO (sem resistor)
   -------------------------------------
     pino (D2, D3 ou D4) ──── [ BOTÃO ] ──── GND
   O sketch liga o resistor de pull-up interno (INPUT_PULLUP):
   solto = HIGH, apertado = LOW.

   FILTROS (iguais aos do firmware definitivo)
   --------------------------------------------
     • a leitura precisa ficar estável por 30 ms;
     • o mesmo botão não gera outro evento antes de 250 ms (RNF05).
   Segurar o botão apertado conta UMA vez só.

   MENSAGENS EXTRAS
   -----------------
   Ao ligar:          {"status":"pronto","modo":"teste-botoes","baia":"A"}
   Ao trocar de baia: {"status":"baia","baia":"B"}
   O site ignora toda linha que tem "status" — elas servem só
   para você acompanhar pelo Monitor Serial.

   Depois que os sensores chegarem, grave de novo o
   arduino_uno_serial.ino (o firmware definitivo).
   ───────────────────────────────────────────────────────── */

#include <Arduino.h>

// ── Pinos ──
const uint8_t PINO_BOTAO_ENTRADA = 2;
const uint8_t PINO_BOTAO_SAIDA   = 3;
const uint8_t PINO_BOTAO_BAIA    = 4;

const uint8_t PINO_LED_ENTRADA = 12; // LED verde
const uint8_t PINO_LED_SAIDA   = 13; // LED vermelho (e o LED "L" da placa)
const uint8_t PINO_BUZZER      = 11;

// ── Baias ──
const uint8_t NUM_BAIAS = 4;
const char* NOMES_BAIAS[NUM_BAIAS] = { "A", "B", "C", "D" };
uint8_t baiaSelecionada = 0; // 0 = A

// ── Tempos (ms) ──
const unsigned long ESTABILIDADE_MS = 30;
const unsigned long DEBOUNCE_MS     = 250;
const unsigned long DURACAO_LED_MS  = 150;
const unsigned int  FREQ_ENTRADA_HZ = 2000; // bipe agudo
const unsigned int  FREQ_SAIDA_HZ   = 800;  // bipe grave
const unsigned int  FREQ_BAIA_HZ    = 1400;

// ── Um botão com filtro de ruído ──
struct Botao {
  uint8_t pino;
  int bruto;                       // última leitura crua
  bool apertado;                   // estado filtrado
  unsigned long ultimaMudanca;     // quando a leitura crua mudou
  unsigned long ultimoAcionamento; // quando foi aceito como apertado
};

Botao botaoEntrada = { PINO_BOTAO_ENTRADA, HIGH, false, 0, 0 };
Botao botaoSaida   = { PINO_BOTAO_SAIDA,   HIGH, false, 0, 0 };
Botao botaoBaia    = { PINO_BOTAO_BAIA,    HIGH, false, 0, 0 };

// LEDs apagam sozinhos, sem delay(), para a leitura nunca parar
unsigned long ledEntradaAteh = 0;
unsigned long ledSaidaAteh   = 0;
bool ledEntradaAceso = false;
bool ledSaidaAceso   = false;

// ─────────────────────────────────────────────────────────

void setup() {
  Serial.begin(9600); // precisa ser igual ao BAUD_RATE do site

  pinMode(PINO_BOTAO_ENTRADA, INPUT_PULLUP);
  pinMode(PINO_BOTAO_SAIDA,   INPUT_PULLUP);
  pinMode(PINO_BOTAO_BAIA,    INPUT_PULLUP);

  pinMode(PINO_LED_ENTRADA, OUTPUT);
  pinMode(PINO_LED_SAIDA,   OUTPUT);
  pinMode(PINO_BUZZER,      OUTPUT);

  // Três piscadas dos dois LEDs: "estou vivo" (caso de teste CT01)
  piscarLeds(3);

  Serial.print("{\"status\":\"pronto\",\"modo\":\"teste-botoes\",\"baia\":\"");
  Serial.print(NOMES_BAIAS[baiaSelecionada]);
  Serial.println("\"}");
}

void loop() {
  unsigned long agora = millis();

  if (foiApertado(botaoEntrada, agora)) {
    enviarEvento("entrada");
    acenderLed(PINO_LED_ENTRADA, ledEntradaAceso, ledEntradaAteh, agora);
    tone(PINO_BUZZER, FREQ_ENTRADA_HZ, DURACAO_LED_MS);
  }

  if (foiApertado(botaoSaida, agora)) {
    enviarEvento("saida");
    acenderLed(PINO_LED_SAIDA, ledSaidaAceso, ledSaidaAteh, agora);
    tone(PINO_BUZZER, FREQ_SAIDA_HZ, DURACAO_LED_MS);
  }

  if (foiApertado(botaoBaia, agora)) {
    trocarBaia();
  }

  apagarLedSePassouTempo(PINO_LED_ENTRADA, ledEntradaAceso, ledEntradaAteh, agora);
  apagarLedSePassouTempo(PINO_LED_SAIDA,   ledSaidaAceso,   ledSaidaAteh,   agora);
}

/**
 * Devolve true UMA vez, no instante em que o botão passa de solto
 * para apertado (depois dos filtros de 30 ms e 250 ms).
 */
bool foiApertado(Botao &b, unsigned long agora) {
  int leitura = digitalRead(b.pino);

  if (leitura != b.bruto) {          // mudou: recomeça a contar a estabilidade
    b.bruto = leitura;
    b.ultimaMudanca = agora;
    return false;
  }
  if (agora - b.ultimaMudanca < ESTABILIDADE_MS) return false;

  bool apertadoAgora = (leitura == LOW);
  if (apertadoAgora == b.apertado) return false;

  // RNF05: o mesmo botão não é aceito de novo antes de 250 ms
  if (apertadoAgora && b.ultimoAcionamento != 0 &&
      agora - b.ultimoAcionamento < DEBOUNCE_MS) return false;

  b.apertado = apertadoAgora;
  if (apertadoAgora) {
    b.ultimoAcionamento = agora;
    return true;                     // acabou de ser apertado
  }
  return false;                      // acabou de ser solto: não gera evento
}

/** Envia a mesma linha JSON do firmware definitivo. */
void enviarEvento(const char* tipo) {
  Serial.print("{\"baia\":\"");
  Serial.print(NOMES_BAIAS[baiaSelecionada]);
  Serial.print("\",\"evento\":\"");
  Serial.print(tipo);
  Serial.println("\"}");
}

/** A → B → C → D → A, com sinal sonoro/luminoso de qual baia ficou. */
void trocarBaia() {
  baiaSelecionada = (baiaSelecionada + 1) % NUM_BAIAS;

  Serial.print("{\"status\":\"baia\",\"baia\":\"");
  Serial.print(NOMES_BAIAS[baiaSelecionada]);
  Serial.println("\"}");

  // 1 piscada/bipe para A, 2 para B, 3 para C, 4 para D.
  // Aqui o delay() é aceitável: são menos de 1,2 s e só ao trocar de baia.
  for (uint8_t i = 0; i <= baiaSelecionada; i++) {
    digitalWrite(PINO_LED_ENTRADA, HIGH);
    digitalWrite(PINO_LED_SAIDA, HIGH);
    tone(PINO_BUZZER, FREQ_BAIA_HZ, 80);
    delay(130);
    digitalWrite(PINO_LED_ENTRADA, LOW);
    digitalWrite(PINO_LED_SAIDA, LOW);
    delay(150);
  }
  ledEntradaAceso = false;
  ledSaidaAceso = false;
}

void piscarLeds(uint8_t vezes) {
  for (uint8_t i = 0; i < vezes; i++) {
    digitalWrite(PINO_LED_ENTRADA, HIGH);
    digitalWrite(PINO_LED_SAIDA, HIGH);
    delay(120);
    digitalWrite(PINO_LED_ENTRADA, LOW);
    digitalWrite(PINO_LED_SAIDA, LOW);
    delay(120);
  }
}

void acenderLed(uint8_t pino, bool &aceso, unsigned long &ateh, unsigned long agora) {
  digitalWrite(pino, HIGH);
  aceso = true;
  ateh = agora + DURACAO_LED_MS;
}

void apagarLedSePassouTempo(uint8_t pino, bool &aceso, unsigned long ateh, unsigned long agora) {
  // (long)(agora - ateh) >= 0 continua certo quando o millis() reinicia
  if (aceso && (long)(agora - ateh) >= 0) {
    digitalWrite(pino, LOW);
    aceso = false;
  }
}
