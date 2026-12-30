<?php

namespace CRDSS\API\Clients;

use GuzzleHttp\Client;

class ScoringClient {
    
    private Client $client;

    public function __construct() {
        $this->client = new Client([
            'base_uri' => 'http://localhost:8082/v1/',
            'headers' => [
                'Accept' => 'application/json'
            ],
            'http_errors' => false,
            'timeout' => 5
        ]);
    }

    public function get_models(): array {
        return $this->request('GET', 'models');
    }

    public function get_required_inputs(string $model_version): array {
        
        $version = rawurlencode($model_version);

        return $this->request(
            'GET',
            "models/{$version}/input-shema"
        );
    }

    public function evaluate(string $model_version, array $data): array {

        $version = rawurldecode($model_version);

        return $this->request(
            'POST',
            "models/{$version}/evaluate",
            ['json' => $data]
        );
    }

    private function request(string $method, string $path, array $options = []): array {

        $response = $this->client->request($method, $path, $options);

        return [
            'status' => $response->getStatusCode(),
            'body' => json_decode(
                (string) $response->getBody(),
                true,
                512,
                JSON_THROW_ON_ERROR
            )
        ];
    }
}