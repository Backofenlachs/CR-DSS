from pathlib import Path

from services.calculation_service import CalculationService
from services.io_handler import IOHandler 
from services.scoring_service import ScoringService

from dependency.metric_dependency_resolver import MetricDependencyResolver

def run_score(data: dict, mode_version: str) -> dict:
    # Services
    io = IOHandler()
    calc = CalculationService()
    score = ScoringService()
    dm = MetricDependencyResolver()

    #APLID = sys.argv[1] # ApplicantId

    #data_dir = Path(__file__).resolve().parent.parent / 'data'
    #loan_request_file = APLID  + '_loan-request.json'
    #loan_result_file = APLID + '_loan-result.json'

    # read Input
    APPLICANT_DATA = data  

    # validate and select Scoring Model
    score.select(mode_version)
    
    
    # resolve Metric Dependencies
    DEPENDENCY_PLAN = dm.buildDependencyPlan(score.getRequiredData(), calc.metrics_registry)
    

    # validate inputs
    io.validate_required_inputs(DEPENDENCY_PLAN.required_inputs, APPLICANT_DATA)
    

    # calculations
    CALCULATION_RESULT = calc.start(DEPENDENCY_PLAN.scoring_required_metrics, APPLICANT_DATA, DEPENDENCY_PLAN.calculation_plan)

    print('required Inputs: ', DEPENDENCY_PLAN.required_inputs)

    # merge the calculationresults and the needed inputs in scoringData
    ScoringData = CALCULATION_RESULT.copy()
    for required_input in DEPENDENCY_PLAN.scoring_required_inputs:
        ScoringData[required_input] = APPLICANT_DATA[required_input]

    # Scoring
    SCORE_RESULT = score.evaluate(ScoringData)


    ## OutputData
    applicant_result = {
        "applicant_number": APPLICANT_DATA["application_number"],
        "result": SCORE_RESULT,
    }

    # Write Output
    print(f"Risk Assessment Decision: {SCORE_RESULT}")      

    return applicant_result


def resolve_required_inputs(model_version: str) -> dict:
    
    score = ScoringService()
    dm = MetricDependencyResolver()
    calc = CalculationService()


    score.select(model_version)

    DEPENDENCY_PLAN = dm.buildDependencyPlan(score.getRequiredData(), calc.metrics_registry)

    required_inputs = DEPENDENCY_PLAN.required_inputs


    return {
        "type": "scoring_input_shema",
        "required_inputs": required_inputs
    }