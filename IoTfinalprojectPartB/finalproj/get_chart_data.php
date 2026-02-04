<?php


header('Content-Type: application/json');
header('Access-Control-Allow-Origin: *');

//database configuration
$servername = "localhost";
$username = "root";
$password = "";
$dbname = "poultry_farm";

//create connection
$conn = new mysqli($servername, $username, $password, $dbname);

//check connection
if ($conn->connect_error) {
    http_response_code(500);
    echo json_encode(['status' => 'error', 'message' => 'Database connection failed']);
    exit();
}

//get sensor type from query parameter
$sensorType = isset($_GET['type']) ? $_GET['type'] : 'all';

//map sensor names to IDs
$sensorTypeMap = [
    'temperature' => '3',
    'humidity' => '2',
    'light' => '1'
];

$response = [];

if ($sensorType === 'all') {
    foreach ($sensorTypeMap as $type => $id) {
        $response[$type] = fetchSensorData($conn, $id);
    }
} else {
    if (isset($sensorTypeMap[$sensorType])) {
        $response = fetchSensorData($conn, $sensorTypeMap[$sensorType]);
    } else {
        http_response_code(400);
        echo json_encode(['status' => 'error', 'message' => 'Invalid sensor type']);
        exit();
    }
}

echo json_encode($response);
$conn->close();

function fetchSensorData($conn, $sensorTypeId) {
    //using a subquery to get last 50 readings per device
    $sql = "
        SELECT owner, sensor_reading, timestamp
        FROM (
            SELECT owner, sensor_reading, timestamp,
                   ROW_NUMBER() OVER (PARTITION BY owner ORDER BY timestamp DESC) AS rn
            FROM sensor_data
            WHERE sensor_type_id = ?
        ) t
        WHERE rn <= 50
        ORDER BY owner, timestamp ASC
    ";
    
    $stmt = $conn->prepare($sql);
    $stmt->bind_param("s", $sensorTypeId);
    $stmt->execute();
    $result = $stmt->get_result();
    
    $dataByDevice = [];
    
    while ($row = $result->fetch_assoc()) {
        preg_match('/device(\d+)/', $row['owner'], $matches);
        $deviceId = isset($matches[1]) ? $matches[1] : 'unknown';
        
        if (!isset($dataByDevice[$deviceId])) {
            $dataByDevice[$deviceId] = [];
        }
        
        $dataByDevice[$deviceId][] = [
            'value' => floatval($row['sensor_reading']),
            'timestamp' => $row['timestamp']
        ];
    }
    
    $stmt->close();
    return $dataByDevice;
}
?>
