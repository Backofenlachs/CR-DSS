<?php

use Psr\Http\Message\ResponseInterface as Response;
use Psr\Http\Message\ServerRequestInterface as Request;
use Slim\Factory\AppFactory;

use GuzzleHttp\Client;

require __DIR__ . '/../vendor/autoload.php';

$app = AppFactory::create();


$app->get('/', function (Request $request, Response $response): Response {
    $response->getBody()->write('Hello World');

    return $response;
});
$app->post('/api/v1/risk-assessment', function (Request $request, Response $response): Response {
    // TODO: validate body data
    $body = json_decode((string) $request->getBody(), true);
    $applicant_data = $body['data'] ?? [];

    $scoring_model = $applicant_data['scoring_model'];
    unset($applicant_data['scoring_model']);

    $applicantId = createAPLID();
    $finalApplicantData = enrichApplicantData($applicant_data, $applicantId);


    try {
        $client = new Client();

        $scoring_response = $client->request('POST', "http://localhost:8082/v1/models/{$scoring_model}/evaluate", [
            'headers' => [
                'Accept' => 'application/json',
            ],
            'json' => $finalApplicantData
        ]);

        $scoring_body = (string) $scoring_response->getBody();

        $scoring_result = json_decode($scoring_body, true);

    } catch (\Throwable $th) {
        error_log('Scoring-Request fehlgeschlagen: ' . $th->getMessage());
        throw new \Exception('Writing data failed: ' . $th->getMessage());
    }

    error_log($scoring_body);

    $data = [
        'meta' => [
            'success'   => true,
            'timestamp' => date(DATE_ATOM)
        ],
        'data' => $scoring_result 
    ];

    $response->getBody()->write(json_encode($data));

    return $response
        ->withHeader('Content-Type', 'application/json')
        ->withHeader('Access-Control-Allow-Origin', '*');
});

$app->get('/api/v1/scoring-models', function (Request $request, Response $response) {
});

$app->get('/api/v1/scoring-models/{model_version}/configuration', function (Request $request, Response $response) {
});

$app->options('/{routes:.*}', function (Request $request, Response $response): Response {
    return $response
        ->withHeader('Access-Control-Allow-Origin', '*')
        ->withHeader('Access-Control-Allow-Headers', 'Content-Type')
        ->withHeader('Access-Control-Allow-Methods', 'GET, POST, PUT, PATCH, DELETE, OPTIONS');
});

$app->run();


// TEMP: enrichment + data validation
function enrichApplicantData(array $data, string $applicantId): array {

    $data['application_number'] = $applicantId;
    
    return $data;
}   


// TEMP: UUIDv4 implementation
// TODO: switch to UUIDv7
function createAPLID() {
    $uuidv4 = sprintf( '%04x%04x-%04x-%04x-%04x-%04x%04x%04x',
        random_int(0, 0xffff),
        random_int(0, 0xffff),
        random_int(0, 0xffff),
        random_int(0, 0x0fff) | 0x4000,
        random_int(0, 0x3fff) | 0x8000,
        random_int(0, 0xffff),
        random_int(0, 0xffff),
        random_int(0, 0xffff)
    );

    return 'APP-'.$uuidv4;
}