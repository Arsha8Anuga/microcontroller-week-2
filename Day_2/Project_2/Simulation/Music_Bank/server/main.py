from fastapi import FastAPI, Request, Form
from fastapi.responses import HTMLResponse, RedirectResponse
from fastapi.staticfiles import StaticFiles
import uvicorn

app = FastAPI()

# Simpan status untuk ESP32
command_state = {"play": False}

html_page = """
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Musik Keypad</title>
<style>
body { background: linear-gradient(to bottom, pink, white); display: flex; justify-content: center; align-items: center; height: 100vh; margin:0; }
form { text-align:center; font-size:24px; }
button { width:50px; height:50px; font-size:24px; margin:5px; border-radius:10px; cursor:pointer; }
.red-button { background:red; color:white; }
.green-button { background:green; color:white; }
</style>
</head>
<body>
<form action='/play' method='post'>
<label for='passcode'>Masukkan Kode Musikmu:</label>
<input type='password' id='passcode' name='passcode' maxlength='4' minlength='4' pattern='\\d{4}' required><br>
<div>
<button type='button' onclick='addToPasscode("1")'>1</button>
<button type='button' onclick='addToPasscode("2")'>2</button>
<button type='button' onclick='addToPasscode("3")'>3</button>
</div>
<div>
<button type='button' onclick='addToPasscode("4")'>4</button>
<button type='button' onclick='addToPasscode("5")'>5</button>
<button type='button' onclick='addToPasscode("6")'>6</button>
</div>
<div>
<button type='button' onclick='addToPasscode("7")'>7</button>
<button type='button' onclick='addToPasscode("8")'>8</button>
<button type='button' onclick='addToPasscode("9")'>9</button>
</div>
<div>
<button type='button' onclick='deleteLastChar()' class='red-button'>Delete</button>
<button type='submit' class='green-button'>Oke</button>
</div>
</form>
<script>
let passcode = "";
function addToPasscode(value){
  if(passcode.length < 4){
    passcode += value;
    document.getElementById('passcode').value = passcode;
  }
}
function deleteLastChar(){
  passcode = passcode.slice(0,-1);
  document.getElementById('passcode').value = passcode;
}
</script>
</body>
</html>
"""

@app.get("/", response_class=HTMLResponse)
async def root():
    return html_page

@app.post("/play")
async def play(passcode: str = Form(...)):
    global command_state
    if passcode == "1234":
        command_state["play"] = True
        return HTMLResponse("<h2>Passcode benar! Musik akan dimainkan di ESP32.</h2>")
    else:
        command_state["play"] = False
        return HTMLResponse("<h2>Passcode salah.</h2>")

@app.get("/command")
async def command():
    """Endpoint yang diakses ESP32 untuk cek apakah harus mainkan musik"""
    global command_state
    if command_state["play"]:
        command_state["play"] = False  # reset agar tidak berulang
        return {"play": True}
    return {"play": False}


if __name__ == "__main__":
    uvicorn.run(app, host="0.0.0.0", port=8000)
