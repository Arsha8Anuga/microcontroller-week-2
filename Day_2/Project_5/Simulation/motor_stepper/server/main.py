from fastapi import FastAPI, Request
from fastapi.responses import HTMLResponse, PlainTextResponse
from fastapi.staticfiles import StaticFiles

app = FastAPI()

# status perintah motor
# "cw", "ccw", "stop"
motor_command = "stop"

@app.get("/", response_class=HTMLResponse)
async def dashboard():
    html = f"""
    <html>
    <head>
    <title>Motor Control</title>
    <style>
    body {{font-family: Arial; text-align:center; background:#f2f2f2;}}
    .btn {{margin:10px; padding:20px; border:none; border-radius:10px; font-size:20px; cursor:pointer; color:white;}}
    .cw {{background:#4CAF50;}}
    .ccw {{background:#2196F3;}}
    .stop {{background:#f44336;}}
    </style>
    </head>
    <body>
    <h1>Kontrol Stepper Motor</h1>
    <h2>Status sekarang: {motor_command.upper()}</h2>
    <a href="/set?cmd=cw"><button class="btn cw">CW</button></a>
    <a href="/set?cmd=ccw"><button class="btn ccw">CCW</button></a>
    <a href="/set?cmd=stop"><button class="btn stop">STOP</button></a>
    </body>
    </html>
    """
    return HTMLResponse(content=html)

@app.get("/set")
async def set_command(cmd: str):
    global motor_command
    motor_command = cmd
    return HTMLResponse(f"<script>window.location='/'</script>")

@app.get("/command")
async def get_command():
    return PlainTextResponse(motor_command)
