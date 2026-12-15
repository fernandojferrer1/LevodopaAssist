#include <Ewma.h>
#include <EwmaT.h>
#include <SingleEMAFilterLib.h>
#include "BluetoothSerial.h"
//----------------------------------------------------------------------------------declaración de variables

// Objeto Bluetooth Serial. Se declara pero HOY NO SE USA para enviar datos: nunca se llama
// SerialBT.begin() en ningún lado. Todo el envío de datos a la PC se hace por el puerto
// Serial USB normal (ver Serial.begin(115200) en setup()). Queda declarado como base para
// una futura transmisión inalámbrica.
BluetoothSerial SerialBT;

// Filtros EWMA (promedio móvil exponencial). El número entre paréntesis es "alpha": cuanto
// más chico, más lento/suave es el filtro (le da menos peso a cada muestra nueva y más peso
// al historial acumulado).
Ewma adcFilter1(0.1);   // Se usa para suavizar la señal cruda antes de promediar el valor base.
Ewma adcFilter2(0.01);  // Promedia el nivel de reposo (yyn) - muy lento, ~1-1.5s de constante de tiempo.
Ewma adcFilter3(0.001); // Declarado pero no se usa en ninguna parte del código actual.

const String device_name = "dopatest"; // Nombre que tendría el dispositivo por Bluetooth (sin uso actual).

const int caltime=2000;   //Tiempo de calibracion (en ms, luego de la espera de estabilización) <----------------------------------------------------------

// Pines de los 3 LEDs de estado (un LED RGB armado con 3 salidas simples, una por color).
const int ledRojo = 33;
const int ledVerde = 25;
const int ledAzul = 26;

// Pin analógico donde se lee la señal EMG ya acondicionada por la etapa analógica (AD620 +
// LM324, con rectificación y suavizado). GPIO35 = ADC1_CH7. Importante: NO usar el alias
// "A19" en esta placa (NodeMCU-32S): en el core de Arduino ese alias apunta a GPIO26, que en
// este diseño es ledAzul (conflicto real de pines).
const int pinSenal = 35;

int analogvalue;  // Declarada pero no se usa en el código actual.
int xn;           // Señal filtrada con adcFilter1 (EWMA) - alimenta el cálculo del valor base (yyn).
int fn;           // Señal cruda (última lectura directa del ADC, sin filtrar). Es la que se compara
                   // contra el umbral para detectar contracciones, la que se usa para trackear el
                   // pico, y la que se manda por Serial como "muestra en vivo".
int yyn;          // Valor base / de reposo: promedio de la señal durante los instantes SIN contracción.
int dtime = 10;   // Declarada pero no se usa (el delay real entre muestras está puesto directo más abajo).

bool mode=true;   // true = grabando/midiendo, false = terminé de medir (dejo de tomar muestras).
bool calib=true;  // true = todavía no calibré el umbral, false = ya calibré.
bool contr=false; // true = en este instante estoy dentro de una contracción detectada.

const int size=100; // Tamaño fijo de los arreglos de abajo. NOTA: no hay chequeo de límites - si en
                     // una medición se detectan más de 100 contracciones, se escribe fuera del
                     // arreglo. No se modifica en este cambio (queda para una revisión posterior).

int con_lth[size];   // Duración (ms) de cada contracción detectada.
int con_sth[size];   // Amplitud/fuerza (pico, en mV) de cada contracción detectada.
int con_tbtw[size];  // Tiempo (ms) entre el fin de una contracción y el inicio de la siguiente.
int con_num=0;       // Cantidad de contracciones detectadas en la medición actual.
float con_xminuto=0; // Contracciones por minuto, extrapolando la cantidad detectada al tiempo total.

int peak_dist[size]; // Distancia (ms) entre el pico de una contracción y el pico de la anterior.
int peak_time[size]; // Instante (millis()) en que se registró el pico de cada contracción.

int thresh;       // Umbral (mV) que separa "hay contracción" de "no hay contracción". Se calcula
                   // una sola vez, en la calibración, al principio de cada medición.
float timer;       // Instante (millis()) en que arrancó la contracción actual.
float timerbtw;    // Instante (millis()) en que terminó la última contracción (para medir el
                    // tiempo hasta que arranque la siguiente).
float timermedicion; // Duración total (ms) de la ventana de medición.
float timer2;      // Declarada pero no se usa.
float timer3=0;    // Se le asigna un valor pero no se usa para nada después (variable muerta).

int peak;          // Valor máximo (mV) visto durante la contracción que está en curso.
int peak_max;      // Valor máximo entre todos los picos de la medición completa.

int suma_peaks=0;  // Acumuladores para calcular los promedios al finalizar la medición.
int suma_lth=0;
int suma_btw=0;
float promedio_peaks=0;
float promedio_lth=0;
float promedio_btw;
//byte buffer;
//----------------------------------------------------------------------------------fin declaración de variables

// Función pensada para cambiar de modo (grabar / no grabar) recibiendo un byte por Serial desde
// la PC. Se llama en varios puntos del código, pero tal como está no forma parte de ningún flujo
// confiable para iniciar/detener una medición desde el software (no está en uso real hoy).
void port_b(bool *mode){//lo que quiero hacer es, si el numero recibido finaliza en una t, cambio el threshold
  if(!Serial.available()){
    return; // Si no llegó nada por Serial, no hace nada.
  }
  int bitbit=Serial.available();
  int numnum=Serial.read(); // Lee un byte del Serial.
  if(numnum==56){ // 56 = código ASCII del carácter '8'.
    if(*mode){
      *mode=false;
      digitalWrite(2,LOW);
      //"Apagar: blanco"
      digitalWrite(ledRojo,HIGH);
      digitalWrite(ledVerde,HIGH);
      digitalWrite(ledAzul,HIGH);
    }
    else {
      digitalWrite(2,HIGH);
      //"Grabar: Azul"
      digitalWrite(ledRojo,LOW);
      digitalWrite(ledVerde,LOW);
      digitalWrite(ledAzul,HIGH);
      *mode=true;
    }
  }
  numnum=0;
  return;
}

unsigned long button_time = 0;
unsigned long last_button_time = 0;

// Rutina de interrupción del botón físico (pin 32, flanco descendente).
// NOTA: tal como está escrita, la primera instrucción es un delay() seguido de ESP.restart()
// incondicional - es decir que CUALQUIER pulsación del botón reinicia la ESP32 de inmediato.
// Todo el código de "alternar modo grabación" que sigue después queda inalcanzable. No se
// modifica en este cambio (no fue lo pedido); queda señalado acá para cuando se revise esta
// parte del firmware.
void IRAM_ATTR isr() {
  delay(500);
  ESP.restart();
  button_time = millis();
  if (button_time - last_button_time > 2500){
    last_button_time=button_time;
if(mode){
    digitalWrite(2,LOW);
    //"Apagar: blanco"
    digitalWrite(ledRojo,HIGH);
    digitalWrite(ledVerde,HIGH);
    digitalWrite(ledAzul,HIGH);
    mode=false;
  }
  else{
    digitalWrite(2,HIGH);
    //"Grabar: Azul"
      digitalWrite(ledRojo,LOW);
      digitalWrite(ledVerde,LOW);
      digitalWrite(ledAzul,HIGH);
    mode=true;
  }
  }

}


void setup() {
  Serial.begin(115200);              // Puerto Serie USB, 115200 baudios - por acá se manda todo a la PC.
  analogSetAttenuation(ADC_11db);    // Rango de entrada del ADC ~0-3.3V (máximo, 4095 cuentas).
  pinMode(2,OUTPUT);
  pinMode(15,OUTPUT);//incluimos 3 leds de estado en los pines 6 para BT, 7 cal y 8 en REC(falta codear el del BT nose como es)
  pinMode(32,INPUT_PULLUP);                                // Pin del botón físico, con pull-up interno.
  attachInterrupt(digitalPinToInterrupt(32),isr,FALLING);  // isr() se dispara al presionar el botón.
    pinMode(ledRojo,OUTPUT);
  pinMode(ledVerde,OUTPUT);
  pinMode(ledAzul,OUTPUT);
}

void loop() {
  int calsignal;
  int aux;
  int timemin;
  int time2min;
  int maxx; // NOTA: se usa más abajo sin inicializar (no se le asigna 0 antes del primer uso).
            // Al arrancar con un valor de memoria indeterminado, la primera comparación
            // "maxx<aux" podría no actualizarlo correctamente. No se corrige en este cambio.

 if(calib){
    //"Estabilizando: Rojo" - espera para que se cargue el capacitor de
    //acoplamiento AC de la 2da etapa (amplificador no inversor) antes de calibrar.
    //Diagnosticado con osciloscopio: sin esta espera, la calibracion se
    //ejecuta sobre una senal todavia distorsionada por el transitorio de carga.
      digitalWrite(ledRojo,HIGH);
      digitalWrite(ledVerde,LOW);
      digitalWrite(ledAzul,LOW);
      delay(5000); // Espera de estabilización antes de calibrar (~5s).

    //"Calibrar: Verde"
      digitalWrite(ledRojo,LOW);
      digitalWrite(ledVerde,HIGH);
      digitalWrite(ledAzul,LOW);
      delay(200);
    unsigned long long tmr2=millis();
    int min=4098; // Arranca en un valor más alto que cualquier lectura posible (máx. real ~3300mV),
                  // para que la primera comparación "aux<min" siempre lo actualice.
    bool prim=true; // Declaradas pero no se usan.
    bool sec=true;
    int base;
    while((millis()-tmr2)<caltime){ // Durante 2s, toma el mínimo y el máximo de la señal en reposo.
      aux= analogReadMilliVolts(pinSenal);
      if(maxx<aux){
        maxx=aux;
      }
      if(aux<min){
        min=aux;
      }

    }
    thresh=min+(maxx-min)*0.3;//valor umbral contraccion, adaptable.ARREGLAR ESTO
    // NOTA: el umbral queda fijo en 30% del rango (mín-máx) visto en esos 2s de calibración.
    // Es una heurística simple y fija, señalada por el propio autor como pendiente de mejorar.
    calib=false;
    digitalWrite(15,LOW);
    //"Apagar: blanco"
    digitalWrite(ledRojo,HIGH);
    digitalWrite(ledVerde,HIGH);
    digitalWrite(ledAzul,HIGH);
  }
                                                  //Termina la calibración
  int a=0;
  int b=0;
  int c=0;
  float sum=0;//tengo dudas si estos tipos de variable son adecuados, capaz habria que usar un long o algo asi.
  float promedio=0;
  float frec=0;
  bool data=false;

  // --- Siembra inicial de fn/xn antes de arrancar el bucle de medición ---
  // fn = primera lectura cruda del ADC. xn = esa misma lectura pasada por el filtro EWMA
  // (adcFilter1), para que el filtro arranque con un valor real en vez de arrancar "vacío".
  fn = analogReadMilliVolts(pinSenal);
  xn = adcFilter1.filter(fn);

  peak=0;
  con_num=0;//pongo el valor del pico y del numero de contracciones en cero
  timerbtw= millis(); // para que el tiempo entre la primer contracc sea 0(?

                                //inicia y termina la medicion solo en 10s, sin var ext. Se puede poner interrupcion externa para finalizar y un bucle q espere mirando el puerto serie para iniciar
  int tiempototalexcel = 10000;
  unsigned long long timerxx =millis(); //tiempo tot 10s de while
  timermedicion = millis();
  while(((millis()-timerxx)<tiempototalexcel)&&mode){//mientras mi variable mode sea verdadera, me quedo dentro del while donde almaceno la cantidad de contracciones, su duracion, la distancia entre sus picos y el valor base cuando no hay contraccion.
    digitalWrite(2,HIGH); //arranca la medición
    //"Grabar: azul"
    digitalWrite(ledRojo,LOW);
    digitalWrite(ledVerde,LOW);
    digitalWrite(ledAzul,HIGH);

    // fn = lectura cruda nueva de este instante. Es la que se usa para detectar contracciones,
    //      trackear el pico, y la que se manda por Serial como "muestra en vivo" (sin cambios
    //      de comportamiento respecto de la versión anterior).
    // xn  = esa MISMA lectura cruda (fn), pasada por el filtro EWMA adcFilter1.
    //       *** CORRECCIÓN: antes esta línea filtraba el "xn" del ciclo anterior en vez de la
    //       muestra nueva (`adcFilter1.filter(xn)`), por lo que el filtro nunca recibía datos
    //       frescos y quedaba prácticamente congelado cerca de su valor inicial. Ahora filtra
    //       la muestra cruda recién leída (`adcFilter1.filter(fn)`). xn es lo único que
    //       alimenta yyn (el valor base/reposo, ver abajo), así que esta corrección es la que
    //       hace que el valor base sea representativo de la señal real del paciente. ***
    fn = analogReadMilliVolts(pinSenal);
    xn = adcFilter1.filter(fn);
    delay(4);
    //Operaciones
    if(!contr){//si no hay contraccion, guardo el nivel que viene del adc y le hago un filtro que hace promedio
      yyn=adcFilter2.filter(xn); //promedio de valor base
    }
    if(fn>thresh && !contr){//si el valor de la señal es superior al umbral y no habia contraccion previamente, activo el timer, determino que hay contraccion y aumento en uno la cantidad de contracciones
      timer=millis();
      con_tbtw[con_num]=millis()-timerbtw;
      timer3=millis();
      //se guarda el tiempo entre la contracción anterior y la actual
      contr=true;
      con_num++;
      }
    if(contr&&(fn>peak)){//aca detecto el valor del pico mientras haya contraccion y guardo el valor y el tiempo en el que se dio.
      peak=fn;
      peak_time[con_num-1]=millis();
    }
    if((fn<thresh) && contr&&((maxx-peak)<(maxx*(0.4+con_num/100))) ){//si el valor de mi señal bajó del umbral y previamente habia contraccion, falseo la variable contraccion y guardo en un arreglo
      contr=false;//su longitud y el valor de su pico
      timerbtw= millis(); //inicio timer para el tiempo entre contracciones
      con_lth[con_num-1]=millis()-timer; //con:num MENOS UNO para que arranque en 0 con la contraccion n°1, xq se supone q se puso en 1 en el if de 2x arriba
      con_sth[con_num-1]=peak;
      peak=0;
      peak_dist[con_num]=peak_time[con_num]-peak_time[con_num-1];//la distancia entre este pico y el anterior va a ser igual a la diferencia entre los tiempos de los picos actual y anterior.
    }
    port_b(&mode);
    data=true;//deberia ser true
// --- --- --- --- ---
   // Serial.print(","); //mando por el serial el valor de la señal separado por comas para poder graficarla en excel
    Serial.println(fn); // Muestra en vivo: se manda la señal cruda, una lectura por línea, sin separador.
    delay(10);
    if(con_tbtw[con_num]>8000){ // Si pasaron más de 8s sin que arranque una nueva contracción,
      mode= false;              // se corta la medición antes de los 10s "nominales".
    }
  }
  if(data){
  timermedicion = -timermedicion +  millis(); //tiempo total q estuvo en el bucle while de medición
  digitalWrite(2,LOW); //dejó de grabar
  //"Apagar: blanco"
    digitalWrite(ledRojo,HIGH);
    digitalWrite(ledVerde,HIGH);
    digitalWrite(ledAzul,HIGH);
  /*if(!data){
    goto next;
  }*/

  peak_max= con_sth[0];
  suma_peaks=0;
  suma_lth=0;
  suma_btw=0;

  // Recorre todas las contracciones detectadas: las manda por Serial (formato ",amplitud,duracion",
  // una por línea) y de paso va acumulando las sumas para sacar los promedios de la medición completa.
  for(int j=0;j<=con_num-1;j++){//leo los arreglos y los escupo al puerto serie y mientras sumo todas las distancias entre pico y pico para luego sacar el promedio
    a = con_sth[j]; //arreglo con los valores de los picos> sacar promedio y valor máx
    b = con_lth[j]; //arreglo con la duración de las contracciones> promedio
    c = con_tbtw[j]; //arreglo c tiempos entre contracciones> promedio
    //sum = sum + peak_dist[j];

    suma_peaks += a;
    suma_lth += b;
    suma_btw += c;

    if(con_sth[j]>peak_max){
      peak_max=con_sth[j];
    }

    Serial.println();
    //Serial.print("Amplitud: ");
    Serial.print(",");
    Serial.print(a);
    //Serial.print("Duracion: ");
    Serial.print(",");
    Serial.print(b);
    delay(10);
  }
  if(con_num!=0){
    promedio_btw= suma_btw/con_num;
  promedio_lth= suma_lth/con_num;
  promedio_peaks= suma_peaks/con_num;
  con_xminuto = 60000*con_num / timermedicion;
  }
  else{
    promedio_btw= 0;
  promedio_lth= 0;
  promedio_peaks= 0;
  con_xminuto = 0;
  }
   //n° de contracciones x minuto: 60.000ms*con_num/timermedicion es regla de 3 extrapolando a 1min'
  //  promedio=sum/con_num;
  //  frec=1000/promedio;

/*    Datos a mandar:
        - N° de contracciones : con_num
        - Tiempo transcurrido : timermedicion
        - N° de contracciones x minuto (comparable) : con_xminuto
        - Amplitud máxima (ver de restarle valor base, ojo) : peak_max
        - Promedio de amplitudes : promedio_peaks
        - Promedio valor base : yyn
        - Promedio duración contracción : promedio_lth
        - Promedio duración entre contraciones : promedio_btw (de between)
        - (?) nombre paciente
        - (?) treshold usado
*/
//Imprimo todo lo de arriba, separado por ','
// Línea resumen final de la medición: 3 campos vacíos + 9 valores numéricos, todos separados
// por comas. Es la línea que el software de la PC usa como marca de "fin de medición".
  Serial.println();
  Serial.print(",");
  Serial.print(",");
  Serial.print(",");
  Serial.print(con_num);
  Serial.print(",");
  Serial.print(timermedicion);
  Serial.print(",");
  Serial.print(con_xminuto);
  Serial.print(",");
  Serial.print(peak_max);
  Serial.print(",");
  Serial.print(promedio_peaks);//
  Serial.print(",");
  Serial.print(yyn);
  Serial.print(",");
  Serial.print(promedio_lth);
  Serial.print(",");
  Serial.print(promedio_btw);
  Serial.print(",");
  Serial.println(thresh);

  //Serial.println("Te_mande_datos_hno");

  data=false;
  mode=false;
  }
  delay(1);
  port_b(&mode);
  }
