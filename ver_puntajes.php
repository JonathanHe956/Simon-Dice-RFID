<html>
<head>
    <meta http-equiv="refresh" content="5">
    <title>Ranking ClassArcade</title>
    <style>
        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; text-align: center; background: #222; color: white;}
        h1 { color: #00ffcc; text-transform: uppercase; letter-spacing: 3px; }
        table { margin: 0 auto; border-collapse: collapse; width: 80%; background: #333; box-shadow: 0 0 20px rgba(0,255,204,0.2); }
        th { background-color: #009977; color: white; padding: 15px; }
        td { border-bottom: 1px solid #555; padding: 10px; color: #ddd; }
        tr:hover { background-color: #444; }
        .score { font-weight: bold; color: #00ffcc; font-size: 1.2em; }
    </style>
</head>
<body>
    <h1>🏆 Ranking: Simon Dice 🏆</h1>
    <table>
        <tr>
            <th>Fecha</th>
            <th>Juego</th>
            <th>Jugador</th>
            <th>Puntaje</th>
        </tr>
        <?php
        // Conectar a DB
        $conn = new mysqli("localhost", "root", "", "ClassArcade");
        if ($conn->connect_error) { die("Error de conexión"); }

        // Seleccionar los mejores puntajes, ordenados por fecha (el más reciente primero)
        $sql = "SELECT * FROM Puntos ORDER BY last_sesion DESC LIMIT 10";
        $result = $conn->query($sql);

        if ($result->num_rows > 0) {
            while($row = $result->fetch_assoc()) {
                echo "<tr>";
                echo "<td>" . $row["last_sesion"] . "</td>";
                echo "<td>" . $row["last_game"] . "</td>";
                echo "<td>" . $row["user"] . "</td>"; // Muestra 'Jugador' por ahora
                echo "<td class='score'>" . $row["score"] . "</td>";
                echo "</tr>";
            }
        } else {
            echo "<tr><td colspan='4'>Aún no hay partidas registradas</td></tr>";
        }
        $conn->close();
        ?>
    </table>
</body>
</html>