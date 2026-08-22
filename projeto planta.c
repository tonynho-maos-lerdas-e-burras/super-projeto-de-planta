#include <WiFi.h>
#include <WebServer.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


// =====================================================
// CONFIGURAÇÕES
// =====================================================

// ---------------------
// LEDs
// ---------------------

int led1 = 12;
int led2 = 14;


// ---------------------
// Sensor de umidade
// ---------------------

int sensorA0 = 32;
int sensorD0 = 27;


// ---------------------
// OLED
// ---------------------

#define LARGURA 128
#define ALTURA 64

#define SDA_PIN 21
#define SCL_PIN 22

Adafruit_SSD1306 display(LARGURA, ALTURA, &Wire, -1);


// ---------------------
// Wi-Fi
// ---------------------

const char* ssid = "VIVOFIBRA-85F0";
const char* password = "F2CCB9A88D";


// ---------------------
// Servidor
// ---------------------

WebServer server(80);


// =====================================================
// VARIÁVEIS DO SENSOR
// =====================================================

int valorumidadeA0;
int valorumidadeD0;


// =====================================================
// SETUP
// =====================================================

void setup() {

  // ---------------------
  // Pinos
  // ---------------------

  pinMode(sensorA0, INPUT);
  pinMode(sensorD0, INPUT);

  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);


  // ---------------------
  // Serial
  // ---------------------

  Serial.begin(115200);


  // ===================================================
  // OLED
  // ===================================================

  Wire.begin(SDA_PIN, SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("Falha no OLED");

    while (true);
  }


  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(25, 0);
  display.println("MONITOR DA PLANTA");

  display.display();


  // ===================================================
  // WI-FI
  // ===================================================

  WiFi.begin(ssid, password);

  Serial.print("Conectando ao Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);

    Serial.print(".");
  }

  Serial.println();

  Serial.println("Wi-Fi conectado!");

  Serial.print("IP do ESP32: ");
  Serial.println(WiFi.localIP());


  // ===================================================
  // PÁGINA PRINCIPAL
  // ===================================================

  server.on("/", []() {

    server.send(200, "text/html", R"rawliteral(

<!DOCTYPE html>

<html>

<head>

    <!-- Título da aba do navegador -->
    <title>Monitor de Umidade</title>


<style>

/* =================================================
   PÁGINA
   ================================================= */

body {

    background: #111;

    color: white;

    font-family: Arial;

    display: flex;

    justify-content: center;

    align-items: center;

    height: 100vh;

    margin: 0;
}


/* =================================================
   CONTAINER PRINCIPAL
   ================================================= */

.painel {

    text-align: center;
}


/* =================================================
   TÍTULO
   ================================================= */

h1 {

    font-size: 25px;

    margin-bottom: 30px;
}


/* =================================================
   MEDIDOR
   ================================================= */

.medidor {

    width: 300px;

    height: 170px;

    position: relative;

    overflow: hidden;

    margin: auto;
}


/* =================================================
   FERRADURA
   ================================================= */

.arco {

    width: 300px;

    height: 300px;

    border-radius: 50%;

    background: #333;

    position: absolute;

    top: 0;

    left: 0;
}


/* =================================================
   CÍRCULO INTERNO
   ================================================= */

.arco::after {

    content: "";

    width: 220px;

    height: 220px;

    background: #111;

    border-radius: 50%;

    position: absolute;

    top: 40px;

    left: 40px;
}


/* =================================================
   PORCENTAGEM
   ================================================= */

.valor {

    position: absolute;

    top: 65px;

    left: 0;

    width: 100%;

    text-align: center;

    color: white;

    font-size: 40px;

    font-weight: bold;

    z-index: 10;
}


/* =================================================
   TEXTO STATUS
   ================================================= */

.status {

    margin-top: 10px;

    font-size: 20px;
}

</style>

</head>


<body>


<div class="painel">


    <!-- Título -->

    <h1>🌱 MONITOR DA PLANTA</h1>


    <!-- =================================================
         MEDIDOR
         ================================================= -->

    <div class="medidor">

        <div class="arco"></div>


        <div class="valor">

            <span id="porcentagem">0</span>%

        </div>

    </div>


    <!-- Status -->

    <div class="status" id="status">

        Lendo sensor...

    </div>


</div>



<script>


// =====================================================
// FUNÇÃO QUE ATUALIZA O MEDIDOR
// =====================================================

function atualizarSensor() {


    // Faz uma requisição para o ESP32
    //
    // O ESP32 vai responder com:
    //
    // {"umidade":68,"solo":true}

    fetch("/dados")


    .then(response => response.json())


    .then(data => {


        // =============================================
        // PEGA A UMIDADE
        // =============================================

        let umidade = data.umidade;


        // =============================================
        // MOSTRA A PORCENTAGEM
        // =============================================

        document.getElementById("porcentagem").innerText = umidade;


        // =============================================
        // TRANSFORMA % EM GRAUS
        // =============================================

        let graus = umidade * 1.8;


        // =============================================
        // ATUALIZA A FERRADURA
        // =============================================

        document.querySelector(".arco").style.background =

            `conic-gradient(

                #00c853 0deg ${graus}deg,

                #333 ${graus}deg 360deg

            )`;


        // =============================================
        // STATUS DO SOLO
        // =============================================

        if (data.solo == true) {

            document.getElementById("status").innerText =
                "🌱 SOLO ÚMIDO";

        }

        else {

            document.getElementById("status").innerText =
                "🏜️ SOLO SECO";

        }


    })

    .catch(error => {

        console.log("Erro ao receber dados:", error);

    });

}


// =====================================================
// ATUALIZA A CADA 1 SEGUNDO
// =====================================================

setInterval(atualizarSensor, 1000);


// Faz uma leitura imediatamente ao abrir a página

atualizarSensor();


</script>


</body>

</html>

    )rawliteral");

  });


  // ===================================================
  // ROTA QUE ENVIA OS DADOS DO SENSOR
  // ===================================================

  server.on("/dados", []() {


    // Lê o sensor analógico

    valorumidadeA0 = analogRead(sensorA0);


    // Converte o valor do sensor para porcentagem

    valorumidadeA0 = map(

      valorumidadeA0,

      3150,
      1200,

      0,
      100

    );


    // Evita valores menores que 0
    // ou maiores que 100

    valorumidadeA0 = constrain(

      valorumidadeA0,

      0,
      100

    );


    // Lê o sensor digital

    valorumidadeD0 = digitalRead(sensorD0);


    // Verifica se o solo está úmido

    bool soloUmido = (valorumidadeD0 == 0);


    // Cria a resposta JSON

    String resposta =

      "{\"umidade\":" +

      String(valorumidadeA0) +

      ",\"solo\":" +

      String(soloUmido ? "true" : "false") +

      "}";


    // Envia para o navegador

    server.send(

      200,

      "application/json",

      resposta

    );

  });


  // ===================================================
  // INICIA O SERVIDOR
  // ===================================================

  server.begin();

  Serial.println("Servidor iniciado!");
}


// =====================================================
// LOOP
// =====================================================

void loop() {


  // Mantém o servidor funcionando

  server.handleClient();


  // ===================================================
  // LEITURA DO SENSOR
  // ===================================================

  valorumidadeA0 = analogRead(sensorA0);


  valorumidadeA0 = map(

    valorumidadeA0,

    3150,
    1200,

    0,
    100

  );


  // Limita entre 0 e 100

  valorumidadeA0 = constrain(

    valorumidadeA0,

    0,
    100

  );


  // Lê o sensor digital

  valorumidadeD0 = digitalRead(sensorD0);


  // ===================================================
  // SERIAL
  // ===================================================

  Serial.print("Umidade encontrada: ");

  Serial.print(valorumidadeA0);

  Serial.println(" %");


  if (valorumidadeD0 == 0) {

    Serial.println("Status: solo umido");

  }

  else {

    Serial.println("Status: solo seco");

  }


  // ===================================================
  // OLED
  // ===================================================

  display.clearDisplay();


  // Título

  display.setTextSize(1);

  display.setCursor(25, 0);

  display.println("MONITOR DA PLANTA");


  // Porcentagem

  display.setTextSize(2);

  display.setCursor(45, 20);

  display.print(valorumidadeA0);

  display.println("%");


  // ===================================================
  // BARRA DO OLED
  // ===================================================

  int tamanhoBarra = map(

    valorumidadeA0,

    0,
    100,

    0,
    100

  );


  display.drawRect(

    14,
    45,
    100,
    8,
    SSD1306_WHITE

  );


  display.fillRect(

    14,
    45,
    tamanhoBarra,
    8,
    SSD1306_WHITE

  );


  // ===================================================
  // STATUS NO OLED
  // ===================================================

  display.setTextSize(1);

  display.setCursor(35, 56);


  if (valorumidadeD0 == 0) {

    display.println("SOLO UMIDO");

  }

  else {

    display.println("SOLO SECO");

  }


  // Mostra tudo no OLED

  display.display();


  // ===================================================
  // LEDs
  // ===================================================

  if (valorumidadeD0 == 0) {

    // Solo úmido

    digitalWrite(led1, LOW);

    digitalWrite(led2, HIGH);

  }

  else {

    // Solo seco

    digitalWrite(led1, HIGH);

    digitalWrite(led2, LOW);

  }


  delay(500);
}
