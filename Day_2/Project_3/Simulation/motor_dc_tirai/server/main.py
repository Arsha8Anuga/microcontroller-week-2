from fastapi import FastAPI, Request, Form
from fastapi.responses import HTMLResponse, JSONResponse

app = FastAPI()

# status tirai: False = tertutup, True = terbuka
tirai_status = {"terbuka": False}

# halaman web
@app.get("/", response_class=HTMLResponse)
async def control_page():
    status = "Terbuka" if tirai_status["terbuka"] else "Tertutup"
    return f"""
    <!DOCTYPE html>
    <html>
    <head>
        <meta charset="utf-8">
        <title>Kontrol Tirai</title>
        <style>
        body {{ font-family: Arial; background: linear-gradient(to bottom,#2E3192,#1BFFFF);
                display:flex; justify-content:center; align-items:center; height:100vh; margin:0; }}
        .container {{ background: rgba(255,255,255,0.9); padding:20px; border-radius:10px; text-align:center; }}
        button {{ padding:10px 20px; margin:10px; font-size:18px; background:#2196F3; color:white; border:none; border-radius:5px; }}
        </style>
    </head>
    <body>
        <div class="container">
            <h2>Status tirai: {status}</h2>
            <form action="/tirai" method="post">
                <button name="aksi" value="buka">Buka Tirai</button>
                <button name="aksi" value="tutup">Tutup Tirai</button>
            </form>
        </div>
    </body>
    </html>
    """

# endpoint untuk menerima POST dari form
@app.post("/tirai")
async def ubah_status(aksi: str = Form(...)):
    if aksi == "buka":
        tirai_status["terbuka"] = True
    elif aksi == "tutup":
        tirai_status["terbuka"] = False
    return HTMLResponse(f"<meta http-equiv='refresh' content='0;url=/' />")

# endpoint yang akan diakses ESP32
@app.get("/command")
async def get_command():
    return JSONResponse({"terbuka": tirai_status["terbuka"]})
