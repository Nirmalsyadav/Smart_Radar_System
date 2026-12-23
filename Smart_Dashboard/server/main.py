import asyncio
from contextlib import asynccontextmanager

from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware

from mqtt_client import start_mqtt, stop_mqtt, get_radar_data


@asynccontextmanager
async def lifespan(app: FastAPI):
    start_mqtt()
    yield
    stop_mqtt()


app = FastAPI(lifespan=lifespan)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"]
)


@app.get("/")
def home():
    return {"message": "Smart Radar API Running"}


@app.get("/api/radar")
def radar_data():
    return get_radar_data()


@app.websocket("/ws/radar")
async def radar_websocket(websocket: WebSocket):
    await websocket.accept()

    try:
        while True:
            await websocket.send_json(get_radar_data())
            await asyncio.sleep(0.2)

    except WebSocketDisconnect:
        pass