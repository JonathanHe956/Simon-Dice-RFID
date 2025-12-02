import serial
import time
import requests

# --- CONFIGURACIÓN ---
# Cambia 'COM12' si vuelves a cambiar de puerto USB
PUERTO_SERIAL = 'COM12' 
BAUD_RATE = 9600

URL_PHP = 'http://localhost/guardar_puntaje.php'
URL_PHP_AUTH = 'http://localhost/check_authorization.php' # Nuevo endpoint para autorización

print(f"------------------------------------------------")
print(f" INICIANDO PUENTE ARDUINO -> BASE DE DATOS")
print(f" Conectando a {PUERTO_SERIAL}...")
print(f"------------------------------------------------")

try:
    # Inicializar la conexión con Arduino
    arduino = serial.Serial(PUERTO_SERIAL, BAUD_RATE, timeout=1)
    time.sleep(2) # Esperamos 2 segundos a que Arduino se reinicie tras conectar
    
    # --- SOLUCIÓN: Limpiar el búfer de entrada ---
    # Lee y descarta cualquier dato inicial que envíe el Arduino al arrancar.
    arduino.flushInput()
    print("Conexión establecida. Esperando datos del juego...")

    while True:
        # Si hay datos esperando en el puerto USB...
        if arduino.in_waiting > 0:
            try:
                # Leemos la línea y quitamos espacios extra
                linea = arduino.readline().decode('utf-8', errors='ignore').strip()

                if "###AUTH_REQ:" in linea:
                    print(f"\n[ARDUINO] Solicitud de autorización: {linea}")
                    rf_id_auth = linea.replace("###AUTH_REQ:", "").replace("###", "")
                    
                    print(f"[PYTHON] Verificando autorización para RF_ID: {rf_id_auth}")
                    datos_auth = {'rf_id': rf_id_auth}
                    respuesta_auth = requests.post(URL_PHP_AUTH, data=datos_auth)
                    
                    auth_status = "UNAUTHORIZED" # Estado por defecto si algo falla
                    if respuesta_auth.status_code == 200:
                        auth_status = respuesta_auth.text.strip()
                        print(f"PHP responde: {auth_status}")
                    else:
                        print(f"ERROR SERVIDOR AUTH: Código {respuesta_auth.status_code}")
                        auth_status = "ERROR_SERVER" # Para que Arduino sepa que hubo un problema en el servidor

                    # Enviar respuesta de autorización de vuelta a Arduino
                    # Es crucial añadir un salto de línea '\n' para que Serial.readStringUntil() funcione bien en Arduino
                    arduino.write(f"###AUTH_RESP:{auth_status}###\n".encode('utf-8'))
                    print(f"[PYTHON] Enviado a Arduino: ###AUTH_RESP:{auth_status}###")

                elif "###DATA:" in linea: # Lógica existente para enviar puntajes
                    print(f"\n[ARDUINO] Recibido datos de juego: {linea}")
                    
                    # 1. Limpiar el mensaje para quitar ###DATA: y ###
                    datos_limpios = linea.replace("###DATA:", "").replace("###", "")
                    
                    # 2. Separar por la coma (UID, PUNTAJE)
                    partes = datos_limpios.split(",")
                    
                    if len(partes) == 2:
                        uid_card = partes[0]
                        puntos = partes[1]
                        
                        print(f"[PYTHON] Procesando -> RF_ID: {uid_card} | Puntos: {puntos}")
                        
                        # 3. Preparar datos para enviar a PHP
                        datos_para_enviar = {
                            'rf_id': uid_card,
                            'puntaje': puntos
                        }
                        
                        # 4. Enviar a PHP (Base de Datos)
                        print("[WEB] Enviando puntaje al servidor...")
                        respuesta = requests.post(URL_PHP, data=datos_para_enviar)
                        
                        score_save_status = "ERROR_SAVE" # Estado por defecto si algo falla
                        if respuesta.status_code == 200:
                            print(f"ÉXITO: {respuesta.text}")
                            score_save_status = "OK"
                        else:
                            print(f"ERROR SERVIDOR AL GUARDAR: Código {respuesta.status_code}")

                        # Enviar confirmación de guardado de puntaje a Arduino
                        arduino.write(f"###SCORE_SAVED:{score_save_status}###\n".encode('utf-8'))
                        print(f"[PYTHON] Enviado a Arduino: ###SCORE_SAVED:{score_save_status}###")

                    else:
                        print("Formato de datos incorrecto (no se encontró la coma separatoria)")
                        arduino.write(b"###ERROR:BAD_FORMAT###\n") # Informar a Arduino de formato incorrecto
                        print("[PYTHON] Enviado a Arduino: ###ERROR:BAD_FORMAT###")
                else:
                    if linea: # Solo imprimir si la línea no está vacía
                        print(f"[ARDUINO] Mensaje desconocido, descartado: {linea}") # Para depuración
                        
            except Exception as e:
                print(f"Error procesando línea: {e}")

except serial.SerialException:
    print(f"\n ERROR CRÍTICO: No se pudo abrir el puerto {PUERTO_SERIAL}.")
    print("   - Verifica que el cable USB esté conectado.")
    print("   - Verifica que el Monitor Serie de Arduino IDE esté CERRADO.")
    print("   - Verifica que sea el puerto COM correcto.")

except KeyboardInterrupt:
    print("\n Cerrando programa...")
    if 'arduino' in locals() and arduino.is_open:
        arduino.close()