<?php
// check_authorization.php
// Este script verifica si un rf_id está registrado en la tabla AuthorizedCards.

$servername = "192.168.100.102";
$username = "root";
$password = "";
$dbname = "ClassArcade"; // Asegúrate de que sea tu base de datos

$conn = new mysqli($servername, $username, $password, $dbname);

if ($conn->connect_error) {
    error_log("Connection failed: " . $conn->connect_error); // Registra el error en el log del servidor
    echo "ERROR_DB_CONNECTION"; // Mensaje para Python si hay un problema de conexión
    exit();
}

if (isset($_POST['rf_id'])) {
    // --- SOLUCIÓN: Limpiar y estandarizar el RF_ID recibido ---
    // 1. trim() elimina espacios en blanco al inicio y al final.
    // 2. strtoupper() convierte todo a mayúsculas para una comparación consistente.
    $rf_id_recibido = strtoupper(trim($_POST['rf_id']));

    $sql_check = "SELECT rf_id FROM puntos WHERE rf_id = ?";
    $stmt_check = $conn->prepare($sql_check);
    $stmt_check->bind_param("s", $rf_id_recibido);
    $stmt_check->execute();
    $result = $stmt_check->get_result();

    echo ($result->num_rows > 0) ? "AUTHORIZED" : "UNAUTHORIZED";
    $stmt_check->close();
} else {
    echo "NO_RF_ID_PROVIDED"; // Mensaje si no se envió el rf_id
}

$conn->close();
?>