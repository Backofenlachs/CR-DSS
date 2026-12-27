from fastapi import FastAPI, HTTPException

from src.scoring import run_score
from src.services.scoring_service import ScoringService


app = FastAPI()


@app.get("/")
async def get_root():
    return "Welcome to the scoring-service"


@app.post("/v1/models/{model_version}/evaluate")
async def post_evaluate(model_version: str, data: dict):

    if model_version not in ScoringService.SCORING_MODEL_REGISTRY:
        raise HTTPException(
            status_code=404,
            detail="Scoring model not found"
        )

    return run_score(data, model_version)


@app.get("/v1/models/{model_version}/configuration")
async def get_configuration(model_version: str):
    # TODO: dont expose scoring rules from configuration files
    if model_version not in ScoringService.SCORING_MODEL_REGISTRY:
        raise HTTPException(
            status_code=404,
            detail="Scoring model not found"
        )

    return ScoringService.get_configuration(model_version)

@app.get("/v1/models")
async def get_models():
    return {
        "models": list(ScoringService.SCORING_MODEL_REGISTRY.keys())
    }