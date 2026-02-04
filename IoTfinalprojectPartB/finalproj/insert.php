<?php

header('Content-Type: application/json');

//database configuration
$servername = "localhost";
$username = "root";  
$password = "";      
$dbname = "poultry_farm";  

//dreate connection
$conn = new mysqli($servername, $username, $password, $dbname);

//check connection
if ($conn->connect_error) {
    http_response_code(500);
    echo json_encode([
        'status' => 'error',
        'message' => 'Database connection failed: ' . $conn->connect_error
    ]);
    exit();
}

//get parameters
$owner = isset($_GET['SOwner']) ? $_GET['SOwner'] : '';
$sensorTypeID = isset($_GET['SensorTypeID']) ? $_GET['SensorTypeID'] : '';
$sensorReading = isset($_GET['SensorReading']) ? $_GET['SensorReading'] : '';

//validate inputs
if (empty($owner) || empty($sensorTypeID) || empty($sensorReading)) {
    http_response_code(400);
    echo json_encode([
        'status' => 'error',
        'message' => 'Missing required parameters'
    ]);
    exit();
}

//prepare SQL statement
$stmt = $conn->prepare("INSERT INTO sensor_data (owner, sensor_type_id, sensor_reading, timestamp) VALUES (?, ?, ?, NOW())");

if (!$stmt) {
    http_response_code(500);
    echo json_encode([
        'status' => 'error',
        'message' => 'Failed to prepare statement: ' . $conn->error
    ]);
    exit();
}

$stmt->bind_param("sss", $owner, $sensorTypeID, $sensorReading);

//execute query
if ($stmt->execute()) {
    http_response_code(200);
    echo json_encode([
        'status' => 'success',
        'message' => 'Data inserted successfully',
        'id' => $conn->insert_id,
        'owner' => $owner,
        'sensor_type' => $sensorTypeID,
        'reading' => $sensorReading
    ]);
} else {
    http_response_code(500);
    echo json_encode([
        'status' => 'error',
        'message' => 'Failed to insert data: ' . $stmt->error
    ]);
}

$stmt->close();
$conn->close();
?>