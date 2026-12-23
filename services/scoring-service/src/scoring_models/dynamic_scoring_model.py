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
        with open(Path(__file__).resolve().parent/'sm-v020.json', 'r', encoding='utf-8') as f:
            raw_config = json.load(f)

        #self.validate_config(config)

        self.config = self.parse_config(raw_config)

        self.REQUIRED_DATA = self.config.required_fields

        pass


    def evaluate(self, data: dict) -> str:
        # TODO: validate the result returned by each pipeline step.
        # TODO: decide on the return type of evaluate() for error cases (Result vs. exception)

        #self.validate_required_fields()
        
        if self.config.validations:
            vali_result = self.check_validations(self.config.validations, data)

            if vali_result.status is ResultStatus.ERROR:
                return vali_result.error


        if self.config.hard_stops:
            stop_result = self.check_hard_stops(self.config.hard_stops, data)

            if (stop_result.value != None):
                return stop_result.value


        if self.config.scoring_table:
            table_result = self.apply_scoring_tabel(self.config.scoring_table, data)

            data.update(table_result.value)


        decision_result = self.apply_decisions(self.config.decisions, data)

        return decision_result.value



    def validate_config(self, config):
        # TODO: define config rules and validate model configuration
        pass

    def validate_required_fields(self, data):
        # TODO: validate Required fields exist in data
        pass

    def check_validations(self, validations: list[ScoreConfValidation], data: dict) -> Result[None]:

        for validation in validations:
            field_val = data[validation.field]
            op_func = OPERATORS[validation.operator]

            if op_func(field_val, validation.value):
                return Result(
                    status=ResultStatus.ERROR,
                    value=None,
                    error=validation.error
                )

        return Result(
            status=ResultStatus.SUCCESS,
            value=None,
            error=None
        )


    def check_hard_stops(self, hard_stops: list[ScoreConfHardStop], data: dict) -> Result[ScoreOutcome]:

        for stop in hard_stops:
            field_val = data[stop.field]
            op_func = OPERATORS[stop.operator]

            if op_func(field_val, stop.value):
                return Result(
                    status=ResultStatus.SUCCESS,
                    value=stop.outcome
                )

        return Result(
            status=ResultStatus.SUCCESS,
            value=None
        )

    def apply_scoring_tabel(self, scoring_table: ScoreConfTable, data: dict) -> Result[dict[str, float]]:
        factor_points: dict[str, int] = {}

        # TODO: clarify what happens when no tier matches

        for factor in scoring_table.factors:
            field_val = data[factor.field]

            for tier in factor.tiers:
                op_func = OPERATORS[tier.operator]

                if op_func(field_val, tier.value):
                    factor_points[factor.field] = tier.points
                    break

        total_score = sum(factor_points.values())

        return Result(
            status=ResultStatus.SUCCESS,
            value={scoring_table.target_field: total_score}
        )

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

            # optional validations
            validations=[
                ScoreConfValidation(
                    field=validation["field"],
                    operator=ScoreOperator(validation["operator"]),
                    value=validation["value"],
                    error=validation["error"]
                ) for validation in config["validations"]
            ] if config.get("validations") is not None else None,

            # optional hard stops
            hard_stops=[
                ScoreConfHardStop(
                    field=stop["field"],
                    operator=ScoreOperator(stop["operator"]),
                    value=stop["value"],
                    outcome=stop["outcome"],
                    reason=stop["reason"]
                ) for stop in config["hard_stops"]
            ] if config.get("hard_stops") is not None else None,

            # Optional scoring table
            scoring_table=ScoreConfTable(
                target_field=config["scoring_table"]["target_field"],
                factors=[
                    ScoreConfFactor(
                        field=factor["field"],
                        tiers=[
                            ScoreConfTier(
                                operator=ScoreOperator(tier["operator"]),
                                value=tier["value"],
                                points=tier["points"]
                            ) for tier in factor["tiers"]
                        ]
                    ) for factor in config["scoring_table"]["factors"]
                ]
            ) if config.get("scoring_table") is not None else None,

            # every configuration must have a decisions section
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