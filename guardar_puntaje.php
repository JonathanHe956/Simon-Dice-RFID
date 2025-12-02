<?php
// guardar_puntaje.php
$servername = "192.168.100.102";
$username = "root";
$password = "";
$dbname = "ClassArcade";

$conn = new mysqli($servername, $username, $password, $dbname);

if ($conn->connect_error) { die("Error conexion: " . $conn->connect_error); }

// AHORA ESPERAMOS 'rf_id' Y 'puntaje'
if (isset($_POST['puntaje']) && isset($_POST['rf_id'])) {
    
    $puntos_a_sumar = (int)$_POST['puntaje']; // Convertimos a número
    $rf_id_recibido = $_POST['rf_id']; // <--- DATO REAL DEL ARDUINO
    $last_sesion = date("Y-m-d H:i:s");

    // 1. VERIFICAR SI LA TARJETA YA EXISTE
    $sql_check = "SELECT score FROM Puntos WHERE rf_id = ?";
    $stmt_check = $conn->prepare($sql_check);
    $stmt_check->bind_param("s", $rf_id_recibido);
    $stmt_check->execute();
    $result = $stmt_check->get_result();

    if ($result->num_rows > 0) {
        // --- SI EXISTE: ACTUALIZAR (SUMAR PUNTOS) ---
        $row = $result->fetch_assoc();
        $puntos_actuales = $row['score'];
        $puntos_totales = $puntos_actuales + $puntos_a_sumar;

        $sql_update = "UPDATE Puntos SET score = ?, last_sesion = ? WHERE rf_id = ?";
        $stmt_update = $conn->prepare($sql_update);
        $stmt_update->bind_param("iss", $puntos_totales, $last_sesion, $rf_id_recibido);

        if ($stmt_update->execute()) {
            echo "Puntos actualizados. Total: " . $puntos_totales;
        } else {
            echo "Error al actualizar";
        }
        $stmt_update->close();

    } else {
        // --- NO EXISTE: INSERTAR NUEVO REGISTRO ---
        $user = "Jugador"; // Aún genérico
        $last_game = "Simon Dice";
        $sql_insert = "INSERT INTO Puntos (rf_id, user, score, last_sesion, last_game) VALUES (?, ?, ?, ?, ?)";
        $stmt_insert = $conn->prepare($sql_insert);
        $stmt_insert->bind_param("ssiss", $rf_id_recibido, $user, $puntos_a_sumar, $last_sesion, $last_game);

        if ($stmt_insert->execute()) {
            echo "Nuevo jugador guardado con " . $puntos_a_sumar . " puntos";
        } else {
            echo "Error al insertar";
        }
        $stmt_insert->close();
    }
    
    $stmt_check->close();
}
$conn->close();
?>