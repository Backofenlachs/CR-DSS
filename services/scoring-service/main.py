from fastapi import FastAPI, HTTPException

from src.scoring import run_score, resolve_required_inputs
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


@app.get("/v1/models/{model_version}/input-shema")
async def get_configuration(model_version: str):
    if model_version not in ScoringService.SCORING_MODEL_REGISTRY:
        raise HTTPException(
            status_code=404,
            detail="Scoring model not found"
        )

    return resolve_required_inputs(model_version)
    

@app.get("/v1/models")
async def get_models():
    keys = ScoringService.SCORING_MODEL_REGISTRY.keys()
    model_infos: list = []

    for key in keys:
        model_infos.append({
            "key": key
        })

    return {
        "type": "scoring_model_informations",
        "models": model_infos
    }