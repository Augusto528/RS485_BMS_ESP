#define RXD2 16
#define TXD2 17
#define RS485_CONTROL 4

// Comando(s) exemplo(s) (pode precisar de ajuste) (237)
  byte tensao_corrente[] = {0xA5, 0x40, 0x90, 0x08, 0x00, 0x00, 0x00, 0x7D}; // 381 -> 125 = 0x7D
  byte tensao_celula[]   = {0xA5, 0x40, 0x91, 0x08, 0x00, 0x00, 0x00, 0x7E}; // 382 -> 126 = 0x7E
  byte temperatura[]     = {0xA5, 0x40, 0x92, 0x08, 0x00, 0x00, 0x00, 0x7F}; // 383 -> 127 = 0x7F
  byte stat_mosfet[]     = {0xA5, 0x40, 0x94, 0x08, 0x00, 0x00, 0x00, 0x81}; // 385 -> 129 = 0x81
  byte falhas[]          = {0xA5, 0x40, 0x95, 0x08, 0x00, 0x00, 0x00, 0x82}; // 386 -> 130 = 0x82

// Comandos usam uma sequencia definida como:
/*
  [0] 0xA5   → Iniciador
  [1] 0x40   → Endereço de quem esta sendo acessado (O Daly pode ser um pouco diferente, como: 0x01, 0x40 ou 0x80)
  [2] CMD    → Comando
  [3] 0x08   → Tamanho da mensagem. Nesse caso, temos uma mensagem com tamanho 8
  [4] 0x00
  [5] 0x00
  [6] 0x00
  [7] Checksum -> (byte0 + byte1 + ... + byte6) & 0xFF -> Descarta quaisquer informaçoes acima de 255...
*/

// Alguns comandos que sao pre estabelecidos e que foram implementados:
/*
  0x90 — Status Geral (Tensão + Corrente)
  0x91 — Tensões das Células
  0x92 — Temperaturas
  0x93 — Porcentagem
  0x94 — Status MOSFET (Carga/Descarga)
  0x95 — Alarmes / Falhas
*/

// Um codigo que permite fazer a transmissao de comando e coleta da resposta pode ser vista em:
/*

  byte resposta[64]; // As respostas geralmente possuem 13 bytes, entao coloquemos um tamanho maior pra evitar erros...
  int n = 0;

  // ===== MODO TRANSMISSÃO =====
  digitalWrite(RS485_CONTROL, HIGH);  // Ativa transmissão
  delay(10);

  // Envio do comando (Usando, como exemplo, o comando de checar a temperatura)
  Serial2.write(temperatura, sizeof(temperatura));
  Serial2.flush();

  Serial.println("Comando enviado.");

  delay(10);

  // ===== MODO RECEPÇÃO =====
  // Passa para o LOW -> Modo de leitura
  digitalWrite(RS485_CONTROL, LOW);

  delay(50);

  // ===== Ler resposta =====
  while (Serial2.available()) {
    byte recebido = Serial2.read();
    resposta[n] = recebido;
    n++;
    Serial.print(recebido, HEX);
    Serial.print(" ");
  }

  n = 0;

  Serial.println();
  Serial.println("-----");

  delay(3000);


*/

// A resposta vem com 13 bytes e seu processamento pode ser feito nas funcoes especificas:
/*

  0    Start
  1    Address
  2    Command
  3    Length
  4    Data1
  5    Data2
  6    Data3
  7    Data4
  8    Data5
  9    Data6
  10   Data7
  11   Data8
  12   Checksum

  Cada resposta de uma "pergunta" vem com 2 bytes de informacao, logo, a resposta pra um comando tera que ser computada no formato:

  int resposta_pra_algo = (array_resposta[n] << 8) | array_resposta[n+1];

  Onde o n sera o byte que queremos analisar. Para cada comando, o byte pode mudar, entao o codigo nao tem somente um valor pra "n"
*/


void lerTensao();
void lerCorrente();
void lerPorcentagem();
void lerTemperatura(); // Ainda vou ver os casos pra implementar essa funçao
void lerCelulas();     // Mesma situaçao da temperatura
void alertas();

void interpretador(byte resposta[13]);


void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2); // UART2

  // Controle do RS485. A escrita estar em LOW / HIGH nos diz se esta em modo de leitura ou transmissao -> LOW = Modo de leitura (ou espera) / HIGH = Transmitindo dados
  pinMode(RS485_CONTROL, OUTPUT);
  digitalWrite(RS485_CONTROL, LOW); // Modo de espera
  
  Serial.println("RS485 iniciado...");
}

void loop() {

  byte resposta[64];
  int n = 0;

  // Transmissao HIGH
  digitalWrite(RS485_CONTROL, HIGH);
  delay(10);

  // Colocar a funcao do comando que quiser. Como exemplo: lerTensao()
  lerTensao();

  

  delay(1000);
}

// Coletar a tensao e a corrente e enviar pro console formatado
void lerTensao(void){

  byte resposta[64];
  int n = 0;

  // Envio do comando
  Serial2.write(tensao_corrente, sizeof(tensao_corrente));
  Serial2.flush(); // Manda o ESP esperar a transmissao desse comando terminar para so depois continuar com o codigo

  Serial.println("Comando enviado.");
  delay(10);

  // Recepçao
  digitalWrite(RS485_CONTROL, LOW);
  delay(50);

  // Leitura da resposta
  while (Serial2.available()) {
    byte recebido = Serial2.read();
    resposta[n] = recebido;
    n++;
    Serial.print(recebido, HEX);
    Serial.print(" ");
  }

  Serial.println();

  // Coleta a resposta, faz o bitshift dos bytes altos e adicioan a informacao dos bytes baixos
  int tensao_bruta = (resposta[4] << 8) | resposta[5];
  float tensao = tensao_bruta / 100.0;

  Serial.print("Tensao: ");
  Serial.println(tensao);

  return;
}

void lerCorrente(void){
  byte resposta[64];
  int n = 0;

  // Envio do comando
  Serial2.write(tensao_corrente, sizeof(tensao_corrente));
  Serial2.flush(); // Manda o ESP esperar a transmissao desse comando terminar para so depois continuar com o codigo

  Serial.println("Comando enviado.");
  delay(10);

  // Recepçao
  digitalWrite(RS485_CONTROL, LOW);
  delay(50);

  // Leitura da resposta
  while (Serial2.available()) {
    byte recebido = Serial2.read();
    resposta[n] = recebido;
    n++;
    Serial.print(recebido, HEX);
    Serial.print(" ");
  }

  Serial.println();

  // Coleta a resposta, faz o bitshift dos bytes altos e adicioan a informacao dos bytes baixos
  int corrente_bruta = (resposta[6] << 8) | resposta[7];
  float corrente = (corrente_bruta - 30000) / 10.0;

  Serial.print("Corrente: ");
  Serial.println(corrente);

  return;
}

void lerPorcentagem(void){
  byte resposta[64];
  int n = 0;

  // Envio do comando
  Serial2.write(tensao_corrente, sizeof(tensao_corrente));
  Serial2.flush(); // Manda o ESP esperar a transmissao desse comando terminar para so depois continuar com o codigo

  Serial.println("Comando enviado.");
  delay(10);

  // Recepçao
  digitalWrite(RS485_CONTROL, LOW);
  delay(50);

  // Leitura da resposta
  while (Serial2.available()) {
    byte recebido = Serial2.read();
    resposta[n] = recebido;
    n++;
    Serial.print(recebido, HEX);
    Serial.print(" ");
  }

  Serial.println();

  // Coleta a resposta, faz o bitshift dos bytes altos e adicioan a informacao dos bytes baixos
  int porcentagem_bruta = (resposta[8] << 8) | resposta[9];
  float porcentagem = porcentagem_bruta / 10.0;

  Serial.print("Porcentagem: ");
  Serial.println(porcentagem);

  return;
}

void alertas(){

  byte resposta[64];
  int n = 0;

  Serial2.write(falhas, sizeof(falhas));
  Serial2.flush();

  Serial.println("Comando enviado.");
  delay(10);

  digitalWrite(RS485_CONTROL, LOW);
  delay(50);

  while (Serial2.available()) {
  byte recebido = Serial2.read();
  resposta[n] = recebido;
  n++;
  Serial.print(recebido, HEX);
  Serial.print(" ");
  }

  interpretador(resposta);

  return;
}

void interpretador(byte resposta[13]){

  byte alerta1 = resposta[4];
  byte alerta2 = resposta[5];
  
  if (alerta1 == 0 && alerta2 == 0){
    Serial.println("Nenhum erro detectado!");
    return;
  }

  // Erros nas celulas:
  if (alerta1 & (1 << 0)){
    Serial.println("CELULA COM SOBRETENSAO");
  }
  if (alerta1 & (1 << 1)){
    Serial.println("CELULA COM SUBTENSAO");
  }

  // Erros nos packs de baterias:
  if (alerta1 & (1 << 2)){
    Serial.println("PACK COM SOBRETENSAO");
  }
  if (alerta1 & (1 << 3)){
    Serial.println("PACK COM SOBRETENSAO");
  }

  // Erros de temperatura:
  if (alerta1 & (1 << 4)){
    Serial.println("TEMPERATURA ALTA DURANTE CARGA");
  }
  if (alerta1 & (1 << 5)){
    Serial.println("TEMEPRATURA BAIXA PARA CARGA");
  }
  if (alerta1 & (1 << 6)){
    Serial.println("TEMPERATURA ALTA DURANTE DESCARGA");
  }
  if (alerta1 & (1 << 7)){
    Serial.println("MOSFET COM TEMPERATURA ALTA");
  }

  // Erros de corrente / curto:
  if (alerta2 & (1 << 0)){
    Serial.println("CORRENTE DE CARGA MUITO ALTA");
  }
  if (alerta2 & (1 << 1)){
    Serial.println("CORRENTE DE DESCARGA MUITO ALTA");
  }
  if (alerta2 & (1 << 2)){
    Serial.println("CURTO CIRCUITO DETECTADO");
  }
  if (alerta2 & (1 << 3)){
    Serial.println("MOSFET TRAVADO");
  }

  return ;
}
