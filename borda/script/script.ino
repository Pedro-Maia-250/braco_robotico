#include <Servo.h>

Servo a;
Servo b;
Servo c;
Servo d;

// variavel que indica se a velocidade é a normal ou a rapida 0 para normal 1 para rapida
bool speed = false;

// Intervalo (ms) entre cada "passo" do movimento -> controla suavidade
const unsigned long INTERVALO_MOVIMENTO = 20;

// ===================== ESTADO DE CADA SERVO =====================

struct EstadoServo {
  Servo* servo;
  int anguloAtual;
  bool movendoPos;   // true se comando "++" está ativo (a1x)
  bool movendoNeg;   // true se comando "--" está ativo (a0x... na verdade a0/1)
  int limiteInferior;
  int limiteSuperior;
  int posInicial;
  int velocidade;
};

EstadoServo estados[4];

// Índices para facilitar
enum { SERVO_A = 0, SERVO_B = 1, SERVO_C = 2, SERVO_D = 3 };

// ===================== CONTROLE DE RETORNO AO INÍCIO =====================

bool retornandoInicio = false;

// ===================== BUFFER DE LEITURA SERIAL =====================
// Tamanho igual ao buffer de RX padrão da UART do Arduino UNO (SERIAL_RX_BUFFER_SIZE)
char bufferSerial[64];
int posBufferSerial = 0;

// ===================== TIMERS =====================

unsigned long ultimoMovimento = 0;

// ===================== SETUP =====================

void setup() {
  a.attach(3);
  b.attach(5);
  c.attach(6);
  d.attach(9);

  estados[SERVO_A] = { &a, 5, false, false, 5, 175, 5, 5};
  estados[SERVO_B] = { &b, 180, false, false, 140, 180, 180, 4};
  estados[SERVO_C] = { &c, 180, false, false, 50, 180, 180, 4};
  estados[SERVO_D] = { &d, 37, false, false, 0, 37, 37, 2};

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
      // remove \r residual, se houver, antes de fechar a string
      if (posBufferSerial > 0 && bufferSerial[posBufferSerial - 1] == '\r') {
        posBufferSerial--;
      }
      bufferSerial[posBufferSerial] = '\0';

      if (posBufferSerial > 0) {
        processComando(bufferSerial);
      }
      posBufferSerial = 0;
    } else {
      if (posBufferSerial < (int)(sizeof(bufferSerial) - 1)) {
        bufferSerial[posBufferSerial++] = c;
      }
      // se o buffer encher, os bytes excedentes são descartados até o próximo '\n'
    }
  }
}

// Interpreta um comando já isolado (sem \n) e atualiza o estado correspondente.
void processComando(char* cmd) {

  // Comando "parar" -> inicia retorno suave à posição inicial
  if (strcmp(cmd, "parar") == 0) {
    iniciarRetornoInicio();
    return;
  }

  // Comando de velocidade
  if (strcmp(cmd, "s1") == 0) {
    speed = true;
    return;
  }
  if (strcmp(cmd, "s0") == 0) {
    speed = false;
    return;
  }

  // Comandos dos servos: formato <letra><dir><estado>, ex: a11, b01, c10, d00
  if (strlen(cmd) != 3) {
    return; // comando inválido/ignorado
  }

  char letra = cmd[0];
  char direcaoChar = cmd[1];
  char estadoChar = cmd[2];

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
// calcular o próximo ângulo e escrever no servo, respeitando limite inferior, limite superior e speed.

void atualizarServos() {
  for (int i = 0; i < 4; i++) {
    EstadoServo &e = estados[i];

    int delta = 0;
    if (e.movendoPos && !e.movendoNeg) {
      delta = speed ? e.velocidade * 2 : e.velocidade;
    } else if (e.movendoNeg && !e.movendoPos) {
      delta = speed ? -(e.velocidade * 2) : -(e.velocidade);
    }
    // se os dois estiverem ligados ao mesmo tempo (caso raro/erro), não move -> delta = 0

    if (delta != 0) {
      int novoAngulo = e.anguloAtual + delta;
      novoAngulo = constrain(novoAngulo, e.limiteInferior, e.limiteSuperior);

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
  const int passoRetorno = 2;

  for (int i = 0; i < 4; i++) {
    EstadoServo &e = estados[i];

    if (e.anguloAtual != e.posInicial) {
      todosChegaram = false;

      if (e.anguloAtual < e.posInicial) {
        e.anguloAtual = min(e.anguloAtual + passoRetorno, e.posInicial);
      } else {
        e.anguloAtual = max(e.anguloAtual - passoRetorno, e.posInicial);
      }

      e.servo->write(e.anguloAtual);
    }
  }

  if (todosChegaram) {
    retornandoInicio = false;
  }
}
