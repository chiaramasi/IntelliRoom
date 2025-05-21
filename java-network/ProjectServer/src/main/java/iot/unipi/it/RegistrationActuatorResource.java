package iot.unipi.it;


import org.eclipse.californium.core.CoapResource;
import org.eclipse.californium.core.coap.CoAP;
import org.eclipse.californium.core.server.resources.CoapExchange;
import org.json.simple.JSONObject;
import org.json.simple.parser.JSONParser;
 
public class RegistrationActuatorResource extends CoapResource {
 
    public RegistrationActuatorResource(String name) {
        super(name);
    }
 
    @Override
    public void handlePOST(CoapExchange exchange) {
        try {
            String payload = exchange.getRequestText();
            JSONObject json = (JSONObject) new JSONParser().parse(payload);
 
            // Lettura campi dal JSON
            String name = (String) json.get("name");
            String type = (String) json.get("type");
            String status = (String) json.get("status");
            String ip = exchange.getSourceAddress().getHostAddress();
 
            // Validazione semplice
            if (name == null || type == null || status == null) {
                System.err.println("JSON incompleto (manca name, type o status)");
                exchange.respond(CoAP.ResponseCode.BAD_REQUEST, "Missing fields");
                return;
            }
 
            // Log di registrazione
            System.out.printf("[Actuator] %s (%s) registered from %s | status: %s\n",
                              name, type, ip, status);
 
            exchange.respond(CoAP.ResponseCode.CREATED);
 
        } catch (Exception e) {
            System.err.println("Actuator registration failed: " + e.getMessage());
            exchange.respond(CoAP.ResponseCode.BAD_REQUEST, "Invalid JSON");
        }
    }
}