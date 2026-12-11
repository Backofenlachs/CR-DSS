from fastapi import FastAPI

from src.scoring import run_score

app = FastAPI()

@app.get("/")
async def root():
    return "Welcome to the scoring-service"

@app.post("/evaluate")
async def score(req: dict): # TODO: change to ScoreRequest
    
    result = run_score(req)

    return result