#version 330

const float LINEAR_TERM    = 0.0012;
const float QUADRATIC_TERM = 0.00016;
const float MIN_BRIGHTNESS = 0.05;
const int MAX_LIGHTS = 8;

uniform int lightCount = 0;
uniform int lightModes[MAX_LIGHTS];
uniform float lightStrengths[MAX_LIGHTS];
uniform vec2 lightPositions[MAX_LIGHTS];

uniform sampler2D texture0;

in vec2 fragTexCoord;
in vec2 fragPosition;
in vec4 fragColor;

out vec4 finalColor;

float attenuate(float distance, float linearTerm, float quadraticTerm)
{
    float attenuation = 1.0 / (1.0 + linearTerm * distance + quadraticTerm * distance * distance);
    return max(attenuation, MIN_BRIGHTNESS);
}

void main()
{
    vec4 color = texture(texture0, fragTexCoord) * fragColor;
    vec3 finalRGB = color.rgb;

    for (int i = 0; i < lightCount; i++) {
        float distance   = distance(lightPositions[i], fragPosition);
        float brightness = attenuate(distance, LINEAR_TERM, QUADRATIC_TERM);
        float cutoff = 0.48;

        vec3 effectColor = vec3(1.0, 0.86, 0.05); //sdcard
        if (lightModes[i] == 2) {
            effectColor = vec3(1.0, 0.18, 0.0);  //firewall
        }
        else if (lightModes[i] == 3) {
            effectColor = vec3(0.0, 0.78, 1.0);  //encryption
        }
        else if (lightModes[i] == 4) {
            effectColor = vec3(1.0, 1.0, 1.0);  //scanner
        }
        else if (lightModes[i] == 5) {
            effectColor = vec3(1.0, 0.0, 0.75);  //hacker
        }

        float glow = 0.0;
        if (brightness > cutoff) {
            glow = (brightness - cutoff) / (1.0 - cutoff);
        }
        // the closer we are to the location the stronger the color is at that location
        float effectOpacity = glow * lightStrengths[i] * color.a;
        // mix the current colors to include the new location's color
        finalRGB = finalRGB * (1.0 - effectOpacity) + effectColor * effectOpacity;
    }
    finalColor = vec4(finalRGB, color.a);
}
