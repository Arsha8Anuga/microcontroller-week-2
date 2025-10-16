from fastapi import FastAPI, Form
from fastapi.responses import HTMLResponse, JSONResponse

app = FastAPI()

# Password pintu
CORRECT_PASSWORD = "123456"

# Status pintu
door_status = {"terbuka": False}

# Halaman web
@app.get("/", response_class=HTMLResponse)
async def control_page():
    status = "Terbuka" if door_status["terbuka"] else "Terkunci"
    return f"""
    <!DOCTYPE html>
    <html>
    <head>
        <meta charset="utf-8">
        <title>Kontrol Pintu</title>
        <style>
        body {{
            font-family: Arial;
            background: linear-gradient(to bottom,#2E3192,#1BFFFF);
            display:flex; justify-content:center; align-items:center;
            height:100vh; margin:0;
        }}
        .container {{
            background: rgba(255,255,255,0.9);
            padding:20px; border-radius:10px;
            text-align:center;
        }}
        input {{
            padding:10px; font-size:18px; margin-bottom:10px; text-align:center;
        }}
        button {{
            padding:10px 20px; margin:5px;
            font-size:18px; background:#2196F3;
            color:white; border:none; border-radius:5px;
        }}
        </style>
    </head>
    <body>
        <div class="container">
            <h2>Status pintu: {status}</h2>
            <form action="/door" method="post">
                <input type="password" name="password" placeholder="Masukkan Password" maxlength="6" required>
                <br>
                <button name="aksi" value="buka">Buka</button>
                <button name="aksi" value="tutup">Kunci</button>
            </form>
        </div>
    </body>
    </html>
    """

# Endpoint POST untuk ubah status pintu
@app.post("/door")
async def ubah_status(password: str = Form(...), aksi: str = Form(...)):
    if password != CORRECT_PASSWORD:
        return HTMLResponse("<script>alert('Password salah'); window.location='/'</script>")

    if aksi == "buka":
        door_status["terbuka"] = True
    elif aksi == "tutup":
        door_status["terbuka"] = False

    return HTMLResponse("<meta http-equiv='refresh' content='0;url=/' />")

# Endpoint status untuk ESP32
@app.get("/status")
async def get_status():
    return JSONResponse({"terbuka": door_status["terbuka"]})
