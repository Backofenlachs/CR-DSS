from scoring_models.dynamic_scoring_model import DynamicScoringModel

from pathlib import Path
import json

class ScoringService:
    SCORING_MODEL_DIR = Path(__file__).resolve().parent.parent / "scoring_models"

    SCORING_MODEL_REGISTRY = {
        "v0.1.0": "sm-v010.json",
        "v0.2.0": "sm-v020.json"
    }

    def __init__(self):
        print("created ScoringService")
        self.activeModel: DynamicScoringModel | None = None

    def select(self, scoring_model_name: str) -> None:
        if scoring_model_name not in self.SCORING_MODEL_REGISTRY:
            raise ValueError(
                f"[ScoringService.select] unknown scoring model: {scoring_model_name}"
            )
        
        with open(self.SCORING_MODEL_DIR / self.SCORING_MODEL_REGISTRY[scoring_model_name], 'r', encoding='utf-8') as f:
            config = json.load(f)

        self.activeModel = DynamicScoringModel(config)

    def getRequiredData(self) -> list[str]:
        if self.activeModel is None:
            raise ValueError(
                "[ScoringService.getRequiredData] no scoring model selected"
            )

        return self.activeModel.REQUIRED_DATA

    def evaluate(self, data) -> str:
        if self.activeModel is None:
            raise ValueError(
                "[ScoringService.evaluate] no scoring model selected"
            )

        return self.activeModel.evaluate(data)

    @staticmethod
    def get_configuration(scoring_model_name):
        with open(ScoringService.SCORING_MODEL_DIR / ScoringService.SCORING_MODEL_REGISTRY[scoring_model_name], 'r', encoding='utf-8') as f:
            config = json.load(f)

        return config
