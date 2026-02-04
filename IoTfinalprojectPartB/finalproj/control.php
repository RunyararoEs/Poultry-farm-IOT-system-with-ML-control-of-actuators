<?php

$gatewayIP = "10.35.122.97";

?>
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Poultry Farm Control Panel</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #378957ff 0%, #aee1c6ff 100%);
            min-height: 100vh;
            padding: 20px;
        }
        
        .container {
            max-width: 1400px;
            margin: 0 auto;
        }
        
        h1 {
            text-align: center;
            color: white;
            margin-bottom: 30px;
            font-size: 2.5em;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
        }
        
        .tabs {
            display: flex;
            gap: 10px;
            margin-bottom: 20px;
            background: white;
            padding: 10px;
            border-radius: 10px;
            box-shadow: 0 4px 6px rgba(0,0,0,0.1);
        }
        
        .tab-button {
            flex: 1;
            padding: 15px;
            border: none;
            background: #f0f0f0;
            border-radius: 8px;
            font-size: 1.1em;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.3s;
            color: #333;
        }
        
        .tab-button:hover {
            background: #e0e0e0;
            transform: translateY(-2px);
        }
        
        .tab-button.active {
            background: linear-gradient(135deg, #378957ff 0%, #aee1c6ff 100%);
            color: white;
        }
        
        .tab-content {
            display: none;
        }
        
        .tab-content.active {
            display: block;
        }
        
        .status-bar {
            background: white;
            border-radius: 10px;
            padding: 15px;
            margin-bottom: 20px;
            box-shadow: 0 4px 6px rgba(0,0,0,0.1);
        }
        
        .status-bar p {
            margin: 5px 0;
            color: #333;
        }
        
        .devices-grid {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(320px, 1fr));
            gap: 20px;
            margin-bottom: 20px;
        }
        
        .device-card {
            background: white;
            border-radius: 15px;
            padding: 25px;
            box-shadow: 0 8px 16px rgba(0,0,0,0.2);
            transition: transform 0.3s;
        }
        
        .device-card:hover {
            transform: translateY(-5px);
        }
        
        .device-card.offline {
            opacity: 0.6;
            background: #f5f5f5;
        }
        
        .device-card.gate-controller {
            border: 3px solid #FF9800;
        }
        
        .device-header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 20px;
            padding-bottom: 15px;
            border-bottom: 2px solid #eee;
        }
        
        .device-title {
            font-size: 1.5em;
            font-weight: bold;
            color: #378957ff;
        }
        
        .device-badge {
            padding: 5px 10px;
            border-radius: 15px;
            font-size: 0.75em;
            font-weight: bold;
            background: #FF9800;
            color: white;
        }
        
        .status-badge {
            padding: 5px 15px;
            border-radius: 20px;
            font-size: 0.85em;
            font-weight: bold;
        }
        
        .status-badge.online {
            background: #4CAF50;
            color: white;
        }
        
        .status-badge.offline {
            background: #f44336;
            color: white;
        }
        
        .sensor-data {
            margin: 15px 0;
        }
        
        .sensor-row {
            display: flex;
            justify-content: space-between;
            padding: 10px;
            margin: 5px 0;
            background: #f8f9fa;
            border-radius: 8px;
        }
        
        .sensor-label {
            font-weight: 600;
            color: #555;
        }
        
        .sensor-value {
            color: #378957ff;
            font-weight: bold;
        }
        
        .gate-status {
            text-align: center;
            padding: 15px;
            margin: 15px 0;
            border-radius: 8px;
            font-weight: bold;
            font-size: 1.2em;
        }
        
        .gate-status.open {
            background: #c8e6c9;
            color: #2e7d32;
        }
        
        .gate-status.closed {
            background: #ffcdd2;
            color: #c62828;
        }
        
        .control-buttons {
            display: flex;
            gap: 10px;
            margin-top: 20px;
        }
        
        .btn {
            flex: 1;
            padding: 12px 20px;
            border: none;
            border-radius: 8px;
            font-size: 1em;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.3s;
        }
        
        .btn:disabled {
            opacity: 0.5;
            cursor: not-allowed;
        }
        
        .btn-on {
            background: #603906ff;
            color: white;
        }
        
        .btn-on:hover:not(:disabled) {
            background: #6d3d05ff;
            transform: scale(1.05);
        }
        
        .btn-off {
            background: #f44336;
            color: white;
        }
        
        .btn-off:hover:not(:disabled) {
            background: #da190b;
            transform: scale(1.05);
        }
        
        .btn-gate {
            background: #FF9800;
            color: white;
        }
        
        .btn-gate:hover:not(:disabled) {
            background: #F57C00;
            transform: scale(1.05);
        }
        
        .btn-reset {
            background: #2196F3;
            color: white;
        }
        
        .btn-reset:hover:not(:disabled) {
            background: #1976D2;
            transform: scale(1.05);
        }
        
        .led-status {
            text-align: center;
            padding: 10px;
            margin-top: 10px;
            border-radius: 8px;
            font-weight: bold;
        }
        
        .led-status.on {
            background: #c8e6c9;
            color: #2e7d32;
        }
        
        .led-status.off {
            background: #ffcdd2;
            color: #c62828;
        }
        
        .chart-container {
            background: white;
            border-radius: 15px;
            padding: 25px;
            margin-bottom: 20px;
            box-shadow: 0 8px 16px rgba(0,0,0,0.2);
        }
        
        .chart-title {
            font-size: 1.5em;
            font-weight: bold;
            color: #378957ff;
            margin-bottom: 20px;
            text-align: center;
        }
        
        .chart-wrapper {
            position: relative;
            height: 400px;
        }
        
        .loading {
            text-align: center;
            padding: 40px;
            color: white;
            font-size: 1.2em;
        }
        
        .error {
            background: #f44336;
            color: white;
            padding: 15px;
            border-radius: 8px;
            margin-bottom: 20px;
            text-align: center;
        }
        
        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.5; }
        }
        
        .updating {
            animation: pulse 1s infinite;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>Poultry Farm Control Panel</h1>
        
        <div class="tabs">
            <button class="tab-button active" onclick="switchTab('control')">Device Control</button>
            <button class="tab-button" onclick="switchTab('charts')">Historical Data (Device 1)</button>
        </div>
        
        <div id="control-tab" class="tab-content active">
            <div class="status-bar">
                <p><strong>Gateway IP:</strong> <?php echo $gatewayIP; ?></p>
                <p><strong>Last Update:</strong> <span id="lastUpdate">Loading...</span></p>
                <p><strong>Active Devices:</strong> <span id="activeCount">0</span></p>
            </div>
            
            <div id="error" class="error" style="display: none;"></div>
            <div id="devices" class="devices-grid">
                <div class="loading">Loading devices...</div>
            </div>
        </div>
        
        <div id="charts-tab" class="tab-content">
            <div class="chart-container">
                <div class="chart-title">Temperature - Device 1</div>
                <div class="chart-wrapper">
                    <canvas id="temperatureChart"></canvas>
                </div>
            </div>
            
            <div class="chart-container">
                <div class="chart-title">Humidity - Device 1</div>
                <div class="chart-wrapper">
                    <canvas id="humidityChart"></canvas>
                </div>
            </div>
            
            <div class="chart-container">
                <div class="chart-title">Light Level - Device 1</div>
                <div class="chart-wrapper">
                    <canvas id="lightChart"></canvas>
                </div>
            </div>
        </div>
    </div>

    <script>
        const GATEWAY_IP = '<?php echo $gatewayIP; ?>';
        let devices = [];
        let temperatureChart, humidityChart, lightChart;
        let chartUpdateInterval;

        function switchTab(tab) {
            document.querySelectorAll('.tab-button').forEach(btn => {
                btn.classList.remove('active');
            });
            event.target.classList.add('active');
            
            document.querySelectorAll('.tab-content').forEach(content => {
                content.classList.remove('active');
            });
            document.getElementById(tab + '-tab').classList.add('active');
            
            if (tab === 'charts') {
                initCharts();
                updateCharts();
                chartUpdateInterval = setInterval(updateCharts, 5000);
            } else {
                if (chartUpdateInterval) {
                    clearInterval(chartUpdateInterval);
                }
            }
        }

        async function fetchDevices() {
            try {
                const response = await fetch(`http://${GATEWAY_IP}/devices`);
                if (!response.ok) throw new Error('Gateway unreachable');
                
                devices = await response.json();
                updateUI();
                hideError();
            } catch (error) {
                showError('Failed to connect to gateway. Check IP address and network.');
                console.error('Error:', error);
            }
        }

        async function sendCommand(deviceID, command) {
            const btn = event.target;
            btn.disabled = true;
            btn.classList.add('updating');
            
            try {
                const response = await fetch(`http://${GATEWAY_IP}/control?device=${deviceID}&command=${command}`, {
                    method: 'POST'
                });
                
                if (response.ok) {
                    const device = devices.find(d => d.id === deviceID);
                    if (device) {
                        if (command == 1) device.led = 1;
                        else if (command == 0) device.led = 0;
                    }
                    updateUI();
                    setTimeout(fetchDevices, 500);
                }
            } catch (error) {
                showError('Failed to send command');
                console.error('Error:', error);
            } finally {
                btn.disabled = false;
                btn.classList.remove('updating');
            }
        }

        function updateUI() {
            const container = document.getElementById('devices');
            const activeCount = document.getElementById('activeCount');
            const lastUpdate = document.getElementById('lastUpdate');
            
            if (devices.length === 0) {
                container.innerHTML = '<div class="loading">No devices found</div>';
                activeCount.textContent = '0';
                return;
            }
            
            activeCount.textContent = devices.length;
            lastUpdate.textContent = new Date().toLocaleTimeString();
            
            container.innerHTML = devices.map(device => {
                const isOnline = device.age < 10;
                const isGateController = device.id === 3;
                
                if (isGateController) {
                    return createGateControllerCard(device, isOnline);
                } else {
                    return createStandardCard(device, isOnline);
                }
            }).join('');
        }

        function createStandardCard(device, isOnline) {
            const ledState = device.led === 1 ? 'ON' : 'OFF';
            
            return `
                <div class="device-card ${isOnline ? '' : 'offline'}">
                    <div class="device-header">
                        <div class="device-title">Device ${device.id}</div>
                        <div class="status-badge ${isOnline ? 'online' : 'offline'}">
                            ${isOnline ? 'Online' : 'Offline'}
                        </div>
                    </div>
                    
                    <div class="sensor-data">
                        <div class="sensor-row">
                            <span class="sensor-label">Temperature:</span>
                            <span class="sensor-value">${device.temp.toFixed(1)} °C</span>
                        </div>
                        <div class="sensor-row">
                            <span class="sensor-label">Humidity:</span>
                            <span class="sensor-value">${device.humidity.toFixed(1)} %</span>
                        </div>
                        <div class="sensor-row">
                            <span class="sensor-label">Light Level:</span>
                            <span class="sensor-value">${device.light.toFixed(0)}</span>
                        </div>
                        <div class="sensor-row">
                            <span class="sensor-label">Last Seen:</span>
                            <span class="sensor-value">${device.age}s ago</span>
                        </div>
                    </div>
                    
                    <div class="led-status ${device.led ? 'on' : 'off'}">
                        LED Status: ${ledState}
                    </div>
                    
                    <div class="control-buttons">
                        <button class="btn btn-on" 
                                onclick="sendCommand(${device.id}, 1)" 
                                ${!isOnline || device.led === 1 ? 'disabled' : ''}>
                            Turn ON
                        </button>
                        <button class="btn btn-off" 
                                onclick="sendCommand(${device.id}, 0)" 
                                ${!isOnline || device.led === 0 ? 'disabled' : ''}>
                            Turn OFF
                        </button>
                    </div>
                </div>
            `;
        }

        function createGateControllerCard(device, isOnline) {
            return `
                <div class="device-card gate-controller ${isOnline ? '' : 'offline'}">
                    <div class="device-header">
                        <div class="device-title">Device ${device.id}</div>
                        <div style="display: flex; gap: 10px; align-items: center;">
                            <div class="device-badge">GATE CONTROLLER</div>
                            <div class="status-badge ${isOnline ? 'online' : 'offline'}">
                                ${isOnline ? 'Online' : 'Offline'}
                            </div>
                        </div>
                    </div>
                    
                    <div class="gate-status ${device.gate ? 'open' : 'closed'}">
                        GATE ${device.gate ? 'OPEN' : 'CLOSED'}
                    </div>
                    
                    <div class="sensor-data">
                        <div class="sensor-row">
                            <span class="sensor-label">Chicken Count:</span>
                            <span class="sensor-value">${device.chickens} / 10</span>
                        </div>
                        <div class="sensor-row">
                            <span class="sensor-label">Temperature:</span>
                            <span class="sensor-value">${device.temp.toFixed(1)} °C</span>
                        </div>
                        <div class="sensor-row">
                            <span class="sensor-label">Humidity:</span>
                            <span class="sensor-value">${device.humidity.toFixed(1)} %</span>
                        </div>
                        <div class="sensor-row">
                            <span class="sensor-label">Light Level:</span>
                            <span class="sensor-value">${device.light}</span>
                        </div>
                        <div class="sensor-row">
                            <span class="sensor-label">Last Seen:</span>
                            <span class="sensor-value">${device.age}s ago</span>
                        </div>
                    </div>
                    
                    <div class="control-buttons">
                        <button class="btn btn-on" 
                                onclick="sendCommand(${device.id}, 1)" 
                                ${!isOnline || device.led === 1 ? 'disabled' : ''}>
                            LED ON
                        </button>
                        <button class="btn btn-off" 
                                onclick="sendCommand(${device.id}, 0)" 
                                ${!isOnline || device.led === 0 ? 'disabled' : ''}>
                            LED OFF
                        </button>
                    </div>
                </div>
            `;
        }

        function initCharts() {
            if (temperatureChart) return;
            
            const commonOptions = {
                responsive: true,
                maintainAspectRatio: false,
                plugins: {
                    legend: {
                        display: false
                    }
                },
                scales: {
                    x: {
                        display: true,
                        title: {
                            display: true,
                            text: 'Time'
                        }
                    },
                    y: {
                        display: true,
                        title: {
                            display: true,
                            text: 'Value'
                        }
                    }
                }
            };
            
            const tempCtx = document.getElementById('temperatureChart').getContext('2d');
            temperatureChart = new Chart(tempCtx, {
                type: 'line',
                data: { datasets: [] },
                options: {
                    ...commonOptions,
                    scales: {
                        ...commonOptions.scales,
                        y: {
                            ...commonOptions.scales.y,
                            title: { display: true, text: 'Temperature (°C)' }
                        }
                    }
                }
            });
            
            const humCtx = document.getElementById('humidityChart').getContext('2d');
            humidityChart = new Chart(humCtx, {
                type: 'line',
                data: { datasets: [] },
                options: {
                    ...commonOptions,
                    scales: {
                        ...commonOptions.scales,
                        y: {
                            ...commonOptions.scales.y,
                            title: { display: true, text: 'Humidity (%)' }
                        }
                    }
                }
            });
            
            const lightCtx = document.getElementById('lightChart').getContext('2d');
            lightChart = new Chart(lightCtx, {
                type: 'line',
                data: { datasets: [] },
                options: {
                    ...commonOptions,
                    scales: {
                        ...commonOptions.scales,
                        y: {
                            ...commonOptions.scales.y,
                            title: { display: true, text: 'Light Level' }
                        }
                    }
                }
            });
        }

        async function updateCharts() {
            try {
                const response = await fetch('http://localhost/finalproj/get_chart_data.php?type=all');
                const data = await response.json();
                
                // Only show Device 1 data
                if (data.temperature && data.temperature['1']) {
                    updateSingleChart(temperatureChart, data.temperature['1'], '#FF6384', '°C');
                }
                
                if (data.humidity && data.humidity['1']) {
                    updateSingleChart(humidityChart, data.humidity['1'], '#36A2EB', '%');
                }
                
                if (data.light && data.light['1']) {
                    updateSingleChart(lightChart, data.light['1'], '#FFCE56', '');
                }
                
            } catch (error) {
                console.error('Error fetching chart data:', error);
            }
        }

        function updateSingleChart(chart, data, color, unit) {
            const dataset = {
                label: 'Device 1',
                data: data.map(point => ({
                    x: new Date(point.timestamp).toLocaleTimeString(),
                    y: point.value
                })),
                borderColor: color,
                backgroundColor: color + '20',
                borderWidth: 2,
                tension: 0.4,
                fill: true
            };

            chart.data.datasets = [dataset];
            chart.update('none');
        }

        function showError(message) {
            const error = document.getElementById('error');
            error.textContent = message;
            error.style.display = 'block';
        }

        function hideError() {
            document.getElementById('error').style.display = 'none';
        }

        setInterval(fetchDevices, 2000);
        fetchDevices();
    </script>
</body>
</html>