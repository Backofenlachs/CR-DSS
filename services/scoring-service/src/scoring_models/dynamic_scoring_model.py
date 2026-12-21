import operator
from pathlib import Path

from .scoring_types import *


import json

OPERATORS = {
    "==": operator.eq,
    "!=": operator.ne,
    "<": operator.lt,
    "<=": operator.le,
    ">": operator.gt,
    ">=": operator.ge,
    "in": lambda a, b: a in b,
    "between": lambda a, b: b[0] <= a <= b[1],
}

class DynamicScoringModel:

    REQUIRED_DATA: list[str] = []

    def __init__(self):
        print("create DynamicScoring model")

        # TODO: inject configuration
        # TODO: validate injected configuration

        # TEMP: Load from file
        with open(Path(__file__).resolve().parent/'sm-v010.json', 'r', encoding='utf-8') as f:
            raw_config = json.load(f)

        #self.validate_config(config)

        self.config = self.parse_config(raw_config)

        self.REQUIRED_DATA = self.config.required_fields

        pass


    def evaluate(self, data: dict) -> str:

        # TODO: validate Required fields exist in data
        #self.validate_required_fields()
        
        #self.check_validations()
        
        #self.check_hard_stops()

        #scoring = self.apply_scoring_tabel()

        decision_result = self.apply_decisions(self.config.decisions, data)

        return decision_result.value

    def validate_config(self, config):
        pass

    def validate_required_fields(self, data):
        pass



    def check_validations(self, validations: list[ScoreConfValidation]) -> Result[None]:
        pass


    def check_hard_stops(self, hard_stops: list[ScoreConfHardStop]) -> Result[ScoreResult]:
        pass


    def apply_scoring_tabel(self, scoring_table: ScoreConfTable) -> Result[dict[str, float]]:
        pass

    def apply_decisions(self, decisions: ScoreConfDecisions, data: dict) -> Result[ScoreOutcome]:
        for rule in decisions.rules:
            results: list[bool] = []

            for cond in rule.conditions:
                field_val = data[cond.field]
                cond_val = cond.value

                op_func = OPERATORS[cond.operator]

                results.append(op_func(field_val, cond_val))

            if rule.logic == ScoreLogic.AND and all(results):
                return Result(
                    status=ResultStatus.SUCCESS,
                    value=rule.outcome,
                )

        return Result(
            status=ResultStatus.SUCCESS,
            value=decisions.default_outcome,
        )
        

    def parse_config(self, config: dict) -> ScoreConfig:

        decisions = config["decisions"]

        return ScoreConfig(
            type=config["type"],
            name=config["name"],
            id=config["id"],
            required_fields=config["required_fields"],

            decisions=ScoreConfDecisions(
                default_outcome=ScoreOutcome(
                    decisions["default_outcome"]
                ),
                rules=[
                    ScoreConfRule(
                        outcome=ScoreOutcome(rule["outcome"]),
                        logic=ScoreLogic(rule["logic"]),
                        conditions=[
                            ScoreConfCond(
                                field=cond["field"],
                                operator=ScoreOperator(cond["operator"]),
                                value=cond["value"]
                            )
                            for cond in rule["conditions"]
                        ]
                    )
                    for rule in decisions["rules"]
                ]
            )
        )