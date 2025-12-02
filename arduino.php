<?php
echo "Starting script\n";

// 1. Definir el puerto (Cambia COM3 por TU puerto)
$puerto = 'COM12';

echo "Port defined: $puerto\n";

// 2. Configurar el puerto a 9600 baudios (Comando de Windows)
// Esto asegura que la velocidad coincida con el Serial.begin(9600) de Arduino
exec("mode $puerto: BAUD=9600 PARITY=N DATA=8 STOP=1");

echo "Mode command executed\n";

// 3. Abrir el puerto como un archivo
echo "Opening port\n";
$fp = fopen($puerto, "w+");

if (!$fp) {
    echo "Failed to open port\n";
    die("No se pudo abrir el puerto. ¿Está abierto el Monitor Serial de Arduino? Ciérralo.");
} else {
    echo "Port opened successfully\n";
    // 4. Escribir datos (Enviamos un '1' para encender el LED)
    fwrite($fp, "1");
    echo "Data sent: 1\n";

    // Opcional: Leer respuesta del Arduino (puede ser lento en web)
    // $respuesta = fread($fp, 128);
    // echo "Arduino dice: " . $respuesta;

    // 5. Cerrar la conexión
    fclose($fp);
    echo "Connection closed\n";
    echo "Dato enviado correctamente al puerto $puerto\n";
}
?>
