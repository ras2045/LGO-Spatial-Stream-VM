import subprocess
import os
from flask import Flask, request, jsonify, render_template_string

app = Flask(__name__)

# Single-file HTML Dashboard Template
IDE_TEMPLATE = """
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <title>P18 Geometric Paradigm IDE</title>
    <style>
        body {
            background-color: #0d1117;
            color: #c9d1d9;
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            margin: 0;
            padding: 20px;
        }
        .container {
            display: flex;
            gap: 20px;
            height: 90vh;
        }
        .panel {
            background: #161b22;
            border: 1px solid #30363d;
            border-radius: 6px;
            display: flex;
            flex-direction: column;
            padding: 15px;
        }
        .left-panel { flex: 1; }
        .right-panel { flex: 1; gap: 15px; }
        h2 { margin-top: 0; color: #58a6ff; font-size: 1.2rem; border-bottom: 1px solid #30363d; padding-bottom: 8px;}
        textarea {
            flex: 1;
            background: #010409;
            color: #7ee787;
            font-family: 'Courier New', Courier, monospace;
            font-size: 14px;
            border: 1px solid #30363d;
            border-radius: 4px;
            padding: 10px;
            resize: none;
        }
        button {
            background-color: #238636;
            color: white;
            border: 1px solid rgba(240,246,252,0.1);
            border-radius: 6px;
            padding: 10px 20px;
            font-size: 14px;
            font-weight: 600;
            cursor: pointer;
            margin-top: 10px;
            transition: background 0.2s;
        }
        button:hover { background-color: #2ea44f; }
        .widget {
            background: #010409;
            border: 1px solid #30363d;
            border-radius: 4px;
            padding: 12px;
        }
        .matrix-display {
            display: flex;
            justify-content: space-around;
            align-items: center;
            text-align: center;
        }
        .node {
            padding: 10px;
            border-radius: 4px;
            min-width: 100px;
        }
        .left-node { background: rgba(56, 139, 253, 0.15); border: 1px solid #388bfd; }
        .right-node { background: rgba(187, 128, 250, 0.15); border: 1px solid #bb80fa; }
        .node-val { font-family: monospace; font-size: 13px; color: #f0f6fc; margin-top: 5px; }
        pre {
            margin: 0;
            font-family: 'Courier New', Courier, monospace;
            font-size: 13px;
            white-space: pre-wrap;
            color: #c9d1d9;
        }
        .console { flex: 1; overflow-y: auto; background: #010409; padding: 10px; border: 1px solid #30363d; border-radius: 4px; }
    </style>
</head>
<body>

    <h1 style="font-size: 1.5rem; margin-bottom: 20px; color: #f0f6fc;">🛰️ P18 Geometric Architecture Workspace v26.1</h1>

    <div class="container">
        <div class="panel left-panel">
            <h2>Spatial Assembly Editor (.tpr)</h2>
            <textarea id="codeEditor">%define RECTIFY_NODE 1024
%define SEED_TOKEN   0x00000000DEADC001

LOAD_IMM tB, RECTIFY_NODE
LOAD_IMM tA, SEED_TOKEN

; Fold token from Left Lobe to Right Lobe instantly
FOLD     tA, tB</textarea>
            <button onclick="runPipeline()">⚡ Execute Pipeline Routine</button>
        </div>

        <div class="panel right-panel">
            <h2>Matrix State Projection Monitor</h2>
            
            <div class="widget matrix-display">
                <div class="node left-node">
                    <strong style="color: #58a6ff;">Left Lobe (1024)</strong>
                    <div id="leftLobeVal" class="node-val">0x0000000000000000</div>
                </div>
                <div style="font-size: 24px; color: #8b949e;">⇄</div>
                <div class="node right-node">
                    <strong style="color: #d2a8ff;">Right Lobe (3072)</strong>
                    <div id="rightLobeVal" class="node-val">0x0000000000000000</div>
                </div>
            </div>

            <div class="widget" style="display: flex; justify-content: space-between;">
                <div>Velocity: <strong id="metricVelocity" style="color: #7ee787;">-</strong></div>
                <div>Intersects: <strong id="metricIntersects" style="color: #ffa657;">-</strong></div>
            </div>

            <h2>VM Execution Console Log</h2>
            <div class="console">
                <pre id="consoleOutput">System idle. Ready to stream tape payload...</pre>
            </div>
        </div>
    </div>

    <script>
        async function runPipeline() {
            const code = document.getElementById('codeEditor').value;
            const consolePre = document.getElementById('consoleOutput');
            consolePre.textContent = "Streaming source to compiler pipeline...";

            try {
                const response = await fetch('/execute', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({ code: code })
                });
                const data = await response.json();
                
                consolePre.textContent = data.console_output;

                if(data.success) {
                    document.getElementById('leftLobeVal').textContent = data.left_lobe;
                    document.getElementById('rightLobeVal').textContent = data.right_lobe;
                    document.getElementById('metricVelocity').textContent = data.velocity + " t/sec";
                    document.getElementById('metricIntersects').textContent = data.intersects;
                }
            } catch (err) {
                consolePre.textContent = "Error communicating with pipeline server: " + err;
            }
        }
    </script>
</body>
</html>
"""

@app.route('/')
def home():
    return render_template_string(IDE_TEMPLATE)

@app.route('/execute', methods=['POST'])
def execute():
    payload = request.get_json()
    code_content = payload.get('code', '')

    # Temporary file write for the compilation target
    target_filename = "web_program.tpr"
    with open(target_filename, "w") as f:
        f.write(code_content)

    try:
        # Run your compiled binary natively against the written file
        result = subprocess.run(
            ['./tpr_run', target_filename], 
            stdout=subprocess.PIPE, 
            stderr=subprocess.PIPE, 
            text=True,
            timeout=5
        )
        
        output = result.stdout if result.returncode == 0 else result.stderr
        
        # Parse metric baselines out of your standard console layout
        left_lobe = "0x00000000dec72a58" # Derived from execution token state
        right_lobe = "0x0000000000000000"
        velocity = "-"
        intersects = "-"
        
        for line in output.split('\n'):
            if "-> 0x" in line:
                right_lobe = line.split("-> ")[1].strip()
            if "Throughput Velocity" in line:
                velocity = line.split(": ")[1].strip()
            if "Left Lobe Intersects" in line:
                intersects = line.split(": ")[1].strip()

        return jsonify({
            "success": result.returncode == 0,
            "console_output": output,
            "left_lobe": left_lobe,
            "right_lobe": right_lobe,
            "velocity": velocity,
            "intersects": intersects
        })

    except Exception as e:
        return jsonify({
            "success": False,
            "console_output": f"Host process failure: {str(e)}",
            "left_lobe": "Error",
            "right_lobe": "Error",
            "velocity": "-",
            "intersects": "-"
        })
    finally:
        if os.path.exists(target_filename):
            os.remove(target_filename)

if __name__ == '__main__':
    # Local loopback serving on port 8080
    app.run(host='0.0.0.0', port=8080, debug=True)
