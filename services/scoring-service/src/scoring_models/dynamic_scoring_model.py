import operator
from pathlib import Path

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
        with open(Path(__file__).resolve().parent/'scoring_model_example.json', 'r', encoding='utf-8') as f:
            config = json.load(f)

        self.config = config

        self.REQUIRED_DATA = config["required_fields"]

        pass


    def evaluate(self, data: dict) -> str:

        # TODO: validate Required fields exist in data 

        for rule in self.config["rules"]:
            results: list[bool] = []

            for cond in rule["conditions"]:
                field_val = data[cond["field"]]
                cond_val = cond["value"]

                op_func = OPERATORS[cond["operator"]]

                results.append(op_func(field_val, cond_val))

            if rule.get("logic", "AND") == "AND" and all(results):
                return rule["outcome"]

        return self.config.get("default_outcome", "DECLINED")