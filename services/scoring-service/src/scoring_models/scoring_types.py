from dataclasses import dataclass
from typing import Generic, TypeVar
from enum import StrEnum, auto

class ModelState(StrEnum):
    UNINITIALIZED = auto()
    VALIDATING = auto()
    READY = auto()
    INVALID = auto()

# Supported types for all "value" fields in the configuration file
ScoreValue = int | float | str | bool | list[int | float | str | bool]

class ScoreOperator(StrEnum):
    EQ = "=="
    NE = "!="
    LT = "<"
    LE = "<="
    GT = ">"
    GE = ">="
    IN = "in"
    BETWEEN = "between"

class ScoreLogic(StrEnum):
    AND = "AND"
    OR = "OR"
    
class ScoreOutcome(StrEnum):
    APPROVED = "APPROVED"
    REVIEW = "REVIEW"
    DECLINED = "DECLINED"

@dataclass
class ScoreConfCond:
    field: str
    operator: ScoreOperator
    value: ScoreValue
    
@dataclass 
class ScoreConfRule:
    outcome: ScoreOutcome
    logic: ScoreLogic
    conditions: list[ScoreConfCond]


@dataclass
class ScoreConfValidation:
    field: str
    operator: ScoreOperator
    value: ScoreValue
    error: str

class ResultStatus(StrEnum):
    SUCCESS = auto()
    ERROR = auto()

@dataclass 
class ScoreResult:
    result: ScoreOutcome


T = TypeVar("T")

@dataclass
class Result(Generic[T]):
    status: ResultStatus
    value: T | None = None
    error: str | None = None


@dataclass
class ScoreConfTier:
    operator: ScoreOperator
    value: ScoreValue
    points: int

@dataclass
class ScoreConfFactor:
    field: str
    tiers: list[ScoreConfTier]

@dataclass
class ScoreConfHardStop:
    field: str
    operator: ScoreOperator
    value: ScoreValue
    outcome: ScoreOutcome
    reason: str

@dataclass 
class ScoreConfTable:
    target_field: str
    factors: list[ScoreConfFactor]

@dataclass
class ScoreConfDecisions:
    default_outcome: ScoreOutcome
    rules: list[ScoreConfRule]

@dataclass
class ScoreConfig:
    type: str
    name: str
    id: str

    required_fields: list[str] 
    decisions: ScoreConfDecisions

    validations: list[ScoreConfValidation] | None = None
    hard_stops: list[ScoreConfHardStop] | None = None
    scoring_table: ScoreConfTable | None = None