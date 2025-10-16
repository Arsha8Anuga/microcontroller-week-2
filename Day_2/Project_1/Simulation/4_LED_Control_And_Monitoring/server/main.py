from fastapi import FastAPI, Request, Form
from fastapi.responses import HTMLResponse, RedirectResponse

app = FastAPI()
lamp_status = {"lamp1": 0, "lamp2": 0, "lamp3": 0, "lamp4": 0}

html = r"""<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Mengontrol LED</title>
<style>
body { font-family: Arial, sans-serif; background-color: #f0f0f0; text-align: center; padding: 20px; }
h1 { color: #333; }
.control-container { background-color: #008080; box-shadow: 0 0 10px rgba(0,0,0,0.1); border-radius: 5px; display: inline-block; padding: 20px; max-width: 400px; margin: 0 auto; }
.button { font-size: 18px; padding: 10px 20px; background-color: #4CAF50; color: #fff; border: none; border-radius: 5px; cursor: pointer; width: 100%; margin: 10px 0; text-decoration: none; }
.button:hover { background-color: #45a049; }
</style>
</head>
<body>
<h1>Kontrol LED</h1>
<div class="control-container">
<form action='/led' method='POST'>
  <input class="button" type='submit' name='nyala_1' value='Hidupkan Lampu 1'>
  <input class="button" type='submit' name='mati_1' value='Matikan Lampu 1'>
  <input class="button" type='submit' name='nyala_2' value='Hidupkan Lampu 2'>
  <input class="button" type='submit' name='mati_2' value='Matikan Lampu 2'>
  <input class="button" type='submit' name='nyala_3' value='Hidupkan Lampu 3'>
  <input class="button" type='submit' name='mati_3' value='Matikan Lampu 3'>
  <input class="button" type='submit' name='nyala_4' value='Hidupkan Lampu 4'>
  <input class="button" type='submit' name='mati_4' value='Matikan Lampu 4'>
</form>
</div>
</body>
</html>
"""

@app.get("/", response_class=HTMLResponse)
def index():
    return HTMLResponse(content=html, status_code=200)


@app.get("/status")
def get_status():
    return lamp_status


@app.post("/led")
async def handle_led(request: Request):
    form = await request.form()
    possible_names = ["nyala_1","mati_1","nyala_2","mati_2","nyala_3","mati_3","nyala_4","mati_4"]
    for name in possible_names:
        if name in form:
            print("Form action received:", name)
            idx = int(name.split("_")[1])
            lamp_status[f"lamp{idx}"] = 1 if "nyala" in name else 0
    return RedirectResponse("/", status_code=303)
