#include <Servo.h>

// ===================== CONFIGURAÇÃO DOS SERVOS =====================

Servo a;
Servo b;
Servo c;
Servo d;

// Pinos dos servos (ajuste conforme sua ligação real)
const int PIN_A = 3;
const int PIN_B = 5;
const int PIN_C = 6;
const int PIN_D = 9;

// Limites de ângulo (seus servos não aguentam 0-180 completo)
const int LI = 5;    // Limite inferior
const int LS = 250;  // Limite superior
// OBS: servos comuns (SG90, MG90S, etc) só vão de 0 a 180 graus.
// Se o seu for assim, o valor máximo real vai ser travado em 180
// pela própria biblioteca Servo, mesmo que LS seja 250.
// Ajuste esse valor se perceber que ele nunca passa de 180.

// Posição inicial (para onde o braço volta no comando "parar")
const int POS_INICIAL = 90;

// Velocidade base e velocidade "turbo"
const int SPEED_NORMAL = 3;
const int SPEED_FAST = 6;

int speedAtual = SPEED_NORMAL;

// Intervalo (ms) entre cada "passo" do movimento -> controla suavidade
const unsigned long INTERVALO_MOVIMENTO = 20;

// ===================== ESTADO DE CADA SERVO =====================

// Direção do movimento: 0 = parado, 1 = incrementando (++), -1 = decrementando (--)
struct EstadoServo {
  Servo* servo;
  int anguloAtual;
  int direcao;       // -1, 0 ou 1
  bool movendoPos;   // true se comando "++" está ativo (a1x)
  bool movendoNeg;   // true se comando "--" está ativo (a0x... na verdade a0/1)
};

EstadoServo estados[4];

// Índices para facilitar
enum { SERVO_A = 0, SERVO_B = 1, SERVO_C = 2, SERVO_D = 3 };

// ===================== CONTROLE DE RETORNO AO INÍCIO =====================

bool retornandoInicio = false;

// ===================== BUFFER DE LEITURA SERIAL =====================

String bufferSerial = "";

// ===================== TIMERS =====================

unsigned long ultimoMovimento = 0;

// ===================== SETUP =====================

void setup() {
  a.attach(PIN_A);
  b.attach(PIN_B);
  c.attach(PIN_C);
  d.attach(PIN_D);

  estados[SERVO_A] = { &a, POS_INICIAL, 0, false, false };
  estados[SERVO_B] = { &b, POS_INICIAL, 0, false, false };
  estados[SERVO_C] = { &c, POS_INICIAL, 0, false, false };
  estados[SERVO_D] = { &d, POS_INICIAL, 0, false, false };

  for (int i = 0; i < 4; i++) {
    estados[i].servo->write(estados[i].anguloAtual);
  }

  Serial.begin(9600);
}

// ===================== LOOP PRINCIPAL =====================

void loop() {
  lerComandosSerial();

  unsigned long agora = millis();
  if (agora - ultimoMovimento >= INTERVALO_MOVIMENTO) {
    ultimoMovimento = agora;

    if (retornandoInicio) {
      atualizarRetornoInicio();
    } else {
      atualizarServos();
    }
  }
}

// ===================== LEITURA E PARSING DOS COMANDOS =====================
// Responsabilidade: ler bytes da serial, montar linhas (separadas por \n)
// e repassar cada comando completo para processComando().

void lerComandosSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '\n') {
      bufferSerial.trim(); // remove \r e espaços residuais
      if (bufferSerial.length() > 0) {
        processComando(bufferSerial);
      }
      bufferSerial = "";
    } else {
      bufferSerial += c;
    }
  }
}

// Interpreta um comando já isolado (sem \n) e atualiza o estado correspondente.
void processComando(String cmd) {

  // Comando "parar" -> inicia retorno suave à posição inicial
  if (cmd == "parar") {
    iniciarRetornoInicio();
    return;
  }

  // Comando de velocidade
  if (cmd == "s1") {
    speedAtual = SPEED_FAST;
    return;
  }
  if (cmd == "s0") {
    speedAtual = SPEED_NORMAL;
    return;
  }

  // Comandos dos servos: formato <letra><dir><estado>, ex: a11, b01, c10, d00
  if (cmd.length() != 3) {
    return; // comando inválido/ignorado
  }

  char letra = cmd.charAt(0);
  char direcaoChar = cmd.charAt(1);
  char estadoChar = cmd.charAt(2);

  int indice;
  switch (letra) {
    case 'a': indice = SERVO_A; break;
    case 'b': indice = SERVO_B; break;
    case 'c': indice = SERVO_C; break;
    case 'd': indice = SERVO_D; break;
    default: return; // letra inválida, ignora
  }

  bool ligar = (estadoChar == '1');

  if (direcaoChar == '1') {
    // Comando de sentido positivo (++)
    estados[indice].movendoPos = ligar;
  } else if (direcaoChar == '0') {
    // Comando de sentido negativo (--)
    estados[indice].movendoNeg = ligar;
  }

  // Se algum comando manual chegou, cancela retorno automático em andamento
  if (ligar) {
    retornandoInicio = false;
  }
}

// ===================== CONTROLE DOS SERVOS =====================
// Responsabilidade: dado o estado atual (movendoPos/movendoNeg) de cada servo,
// calcular o próximo ângulo e escrever no servo, respeitando LI, LS e speed.

void atualizarServos() {
  for (int i = 0; i < 4; i++) {
    EstadoServo &e = estados[i];

    int delta = 0;
    if (e.movendoPos && !e.movendoNeg) {
      delta = speedAtual;
    } else if (e.movendoNeg && !e.movendoPos) {
      delta = -speedAtual;
    }
    // se os dois estiverem ligados ao mesmo tempo (caso raro/erro), não move -> delta = 0

    if (delta != 0) {
      int novoAngulo = e.anguloAtual + delta;
      novoAngulo = constrain(novoAngulo, LI, LS);

      if (novoAngulo != e.anguloAtual) {
        e.anguloAtual = novoAngulo;
        e.servo->write(e.anguloAtual);
      }
    }
  }
}

// ===================== RETORNO SUAVE À POSIÇÃO INICIAL =====================

void iniciarRetornoInicio() {
  retornandoInicio = true;

  // Cancela qualquer comando manual em andamento
  for (int i = 0; i < 4; i++) {
    estados[i].movendoPos = false;
    estados[i].movendoNeg = false;
  }
}

void atualizarRetornoInicio() {
  bool todosChegaram = true;

  // Velocidade fixa e lenta para o retorno, independente do "speed" do usuário
  const int passoRetorno = 1;

  for (int i = 0; i < 4; i++) {
    EstadoServo &e = estados[i];

    if (e.anguloAtual != POS_INICIAL) {
      todosChegaram = false;

      if (e.anguloAtual < POS_INICIAL) {
        e.anguloAtual = min(e.anguloAtual + passoRetorno, POS_INICIAL);
      } else {
        e.anguloAtual = max(e.anguloAtual - passoRetorno, POS_INICIAL);
      }

      e.servo->write(e.anguloAtual);
    }
  }

  if (todosChegaram) {
    retornandoInicio = false;
  }
}
