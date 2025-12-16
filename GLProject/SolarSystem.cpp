#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <iostream>
#include <filesystem>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const char* vertexShaderSource = R"glsl(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec2 TexCoord;       
out float lightIntensity;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vec3 worldPos = (model * vec4(aPos, 1.0)).xyz;
    vec3 normal = normalize(aPos);
    vec3 dirToCenter = normalize(-worldPos);
    lightIntensity = max(dot(normal, dirToCenter), 0.15);
    
    TexCoord = aTexCoord;  
}
)glsl";


const char* fragmentShaderSource = R"glsl(
#version 330 core
in vec2 TexCoord;
in float lightIntensity;
out vec4 FragColor;

uniform sampler2D myTexture;  
uniform bool GLOW;

void main() {
    vec4 texColor = texture(myTexture, TexCoord);

    if(GLOW){
        FragColor = vec4(texColor.rgb * 2.0, texColor.a);
    } else {
        float fade = clamp(lightIntensity, 0.0, 1.0);
        FragColor = vec4(texColor.rgb * fade, texColor.a);
    }
}
)glsl";

bool running = true;
bool pause = true;
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 1.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
float lastX = 400.0, lastY = 300.0;
float yaw = -90;
float pitch = 0.0;
float deltaTime = 0.0;
float lastFrame = 0.0;

const double G = 6.6743e-11;
float initMass0 = float(pow(10, 22));
float sizeRatio = 30000.0f;
float speedFactor = 500.0f;
int spawnOffSit = 1;

GLFWwindow* StartGLU();
GLuint CreateShaderProgram(const char* vertexSource, const char* fragmentSource);
void CreateVBOVAO(GLuint& VAO, GLuint& VBO, const float* vertices, size_t vertexCount);
void UpdateCam(GLuint shaderProgram, glm::vec3 cameraPos);
void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
glm::vec3 sphericalToCartesian(float r, float theta, float phi);
bool areCollinear(glm::vec3 p1, glm::vec3 p2, glm::vec3 p3);
GLuint LoadTexture(const char* filename);
void PrintControls();




class Object0 {
public:
    GLuint VAO, VBO;
    glm::vec3 position = glm::vec3(0, 0, 0);
    glm::vec3 velocity = glm::vec3(0, 0, 0);
    size_t vertexCount;
    glm::vec4 color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);

    GLuint textureID;
    float mass;
    float density;  
    float radius;
    bool glow;
    Object0(glm::vec3 initPosition, glm::vec3 initVelocity, float mass, float density = 3344, glm::vec4 color = glm::vec4(1.0f, 0.0f, 0.0f, 1.0f), bool Glow = false) {
        this->position = initPosition;
        this->velocity = initVelocity;
        this->mass = mass;
        this->density = density;
        this->radius = pow(((3 * this->mass / this->density) / (4 * 3.14159265359)), (1.0f / 3.0f)) / sizeRatio;
        this->color = color;
        this->glow = Glow;


        
        std::vector<float> vertices = Draw();
        vertexCount = vertices.size();

        CreateVBOVAO(VAO, VBO, vertices.data(), vertexCount);
        textureID = 0;
    }

    std::vector<float> Draw() {
        std::vector<float> vertices;
        int stacks = 16;
        int sectors = 16;

        for (int i = 0; i <= stacks; ++i) {
            float theta1 = i / float(stacks) * glm::pi<float>();
            float theta2 = (i + 1) / float(stacks) * glm::pi<float>();
            for (int j = 0; j < sectors; ++j) {
                float phi1 = j / float(sectors) * 2.0f * glm::pi<float>();
                float phi2 = (j + 1) / float(sectors) * 2.0f * glm::pi<float>();

                glm::vec3 v1 = sphericalToCartesian(radius, theta1, phi1);
                glm::vec3 v2 = sphericalToCartesian(radius, theta1, phi2);
                glm::vec3 v3 = sphericalToCartesian(radius, theta2, phi1);
                glm::vec3 v4 = sphericalToCartesian(radius, theta2, phi2);

                float u1 = j / float(sectors);
                float u2 = (j + 1) / float(sectors);
                float v1_t = i / float(stacks);
                float v2_t = (i + 1) / float(stacks);

                
                vertices.insert(vertices.end(), { v1.x, v1.y, v1.z, u1, v1_t });
                vertices.insert(vertices.end(), { v2.x, v2.y, v2.z, u2, v1_t });
                vertices.insert(vertices.end(), { v3.x, v3.y, v3.z, u1, v2_t });

               
                vertices.insert(vertices.end(), { v2.x, v2.y, v2.z, u2, v1_t });
                vertices.insert(vertices.end(), { v4.x, v4.y, v4.z, u2, v2_t });
                vertices.insert(vertices.end(), { v3.x, v3.y, v3.z, u1, v2_t });
            }
        }
        return vertices;
    }


    void UpdatePos() {
        this->position[0] += this->velocity[0] / speedFactor;
        this->position[1] += this->velocity[1] / speedFactor;
        this->position[2] += this->velocity[2] / speedFactor;
        this->radius = pow(((3 * this->mass / this->density) / (4 * 3.14159265359)), (1.0f / 3.0f)) / sizeRatio;
    }
    void UpdateVertices() {
        
        std::vector<float> vertices = Draw();

       
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    }
    glm::vec3 GetPos() const {
        return this->position;
    }
    void accelerate(float x, float y, float z) {
        this->velocity[0] += x / speedFactor;
        this->velocity[1] += y / speedFactor;
        this->velocity[2] += z / speedFactor;
    }
    float CheckCollision(const Object0& other) {
        float dx = other.position[0] - this->position[0];
        float dy = other.position[1] - this->position[1];
        float dz = other.position[2] - this->position[2];
        float distance = std::pow(dx * dx + dy * dy + dz * dz, (1.0f / 2.0f));
        if (other.radius + this->radius > distance) {
            return -0.2f;
        }
        return 1.0f;
    }
};
std::vector<Object0> objs = {};
int i = 0;
bool now;
bool CheckLunerEclipsw = false;
bool CheckSolarEclipsw = false;
int main() {
    std::cout << "CWD: " << std::filesystem::current_path() << std::endl; 
    PrintControls();
    GLFWwindow* window = StartGLU();
    GLuint shaderProgram = CreateShaderProgram(vertexShaderSource, fragmentShaderSource);

    GLint modelLoc = glGetUniformLocation(shaderProgram, "model");
    GLint objectColorLoc = glGetUniformLocation(shaderProgram, "objectColor");

    glUseProgram(shaderProgram);



    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);


    glm::mat4 projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 750000.0f);
    GLint projectionLoc = glGetUniformLocation(shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
    cameraPos = glm::vec3(0.0f, 1000.0f, 5000.0f);

    objs = { Object0(glm::vec3(5250, 650, 0), glm::vec3(0, 0, -50), 5.97219 * pow(10, 21), 5515 / 10,  glm::vec4(1.0f, 1.0f, 1.0f, 1.0f)),
             Object0(glm::vec3(5000, 650, 0), glm::vec3(0, 0, -500), 5.97219 * pow(10, 23), 5515,  glm::vec4(0.0f, 1.0f, 0.0f, 1.0f)),
             Object0(glm::vec3(0, 0, 0), glm::vec3(0, 0, 0), 1.989 * pow(10, 25), 1414,glm::vec4(1.0f, 1.0f, 0.0f, 1.0f) * glm::vec4(1), true), };
    
    GLuint sunTexture = LoadTexture("sun.jpg");
    GLuint moonTexture = LoadTexture("moon.jpg");
    GLuint earthTexture = LoadTexture("earth.jpg");

    objs[0].textureID = moonTexture;
    objs[1].textureID = earthTexture;
    objs[2].textureID = sunTexture;
    
    while (!glfwWindowShouldClose(window) && running == true) {
        static bool lastState = false;
        now = areCollinear(objs[0].position, objs[1].position, objs[2].position);

        if (now != lastState) {
            lastState = now;
            if (i % 2 == 0 && now) {
                std::cout << "Luner Eclipsw\n";
                if (CheckLunerEclipsw) {
                    pause = true;
                }
                i++;
                CheckLunerEclipsw = false;
                
            }
            else if(i % 2 == 1 && now){
                std::cout << "Solar Eclipsw\n";
                if (CheckSolarEclipsw) {
                    pause= true;
                }
                i++;
                CheckSolarEclipsw = false;
            }
        }
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwSetKeyCallback(window, keyCallback);
        UpdateCam(shaderProgram, cameraPos);
        

       
        glUseProgram(shaderProgram);
        glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);

        


        for (auto& obj : objs) {
            glUniform4f(objectColorLoc, obj.color.r, obj.color.g, obj.color.b, obj.color.a);
            GLuint texID = obj.textureID; 
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texID);
            glUniform1i(glGetUniformLocation(shaderProgram, "myTexture"), 0);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texID);
            glUniform1i(glGetUniformLocation(shaderProgram, "myTexture"), 0);
            for (auto& obj2 : objs) {
                if (&obj2 != &obj) {
                    float dx = obj2.GetPos()[0] - obj.GetPos()[0];
                    float dy = obj2.GetPos()[1] - obj.GetPos()[1];
                    float dz = obj2.GetPos()[2] - obj.GetPos()[2];
                    float distance = sqrt(dx * dx + dy * dy + dz * dz);

                    if (distance > 0) {
                        std::vector<float> direction = { dx / distance, dy / distance, dz / distance };
                        distance *= 1000;
                        double Gforce = (G * obj.mass * obj2.mass) / (distance * distance);


                        float acc1 = Gforce / obj.mass;
                        std::vector<float> acc = { direction[0] * acc1, direction[1] * acc1, direction[2] * acc1 };
                        if (!pause) {
                            obj.accelerate(acc[0], acc[1], acc[2]);
                        }


                        obj.velocity *= obj.CheckCollision(obj2);

                    }
                }
            }

            

            if (!pause) {
                obj.UpdatePos();    
            }
            
            
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, obj.position);
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            if (obj.glow) {
                glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 1);
                
            }
            else {
                glUniform1i(glGetUniformLocation(shaderProgram, "GLOW"), 0);
            }

            glBindVertexArray(obj.VAO);
            glDrawArrays(GL_TRIANGLES, 0, obj.vertexCount / 5);
        }
        
        
        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    for (auto& obj : objs) {
        glDeleteVertexArrays(1, &obj.VAO);
        glDeleteBuffers(1, &obj.VBO);
    }

    

    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;

}

GLFWwindow* StartGLU() {
    if (!glfwInit()) {
        std::cout << "Failed to initialize GLFW, panic" << std::endl;
        return nullptr;
    }
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    GLFWwindow* window = glfwCreateWindow(1300, 900, "The Galaxy", NULL, NULL);
    glViewport(0,0,1200,800);
    if (!window) {
        std::cerr << "Failed to create GLFW window." << std::endl;
        glfwTerminate();
        return nullptr;
    }
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW." << std::endl;
        glfwTerminate();
        return nullptr;
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);

    return window;
}

GLuint CreateShaderProgram(const char* vertexSource, const char* fragmentSource) {

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexSource, nullptr);
    glCompileShader(vertexShader);



    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, nullptr);
    glCompileShader(fragmentShader);



    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);


    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

void CreateVBOVAO(GLuint& VAO, GLuint& VBO, const float* vertices, size_t vertexCount) {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertexCount * sizeof(float), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}


void UpdateCam(GLuint shaderProgram, glm::vec3 cameraPos) {
    glUseProgram(shaderProgram);
    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
    GLint viewLoc = glGetUniformLocation(shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    float cameraSpeed = 10000.0f * deltaTime;
    bool shiftPressed = (mods & GLFW_MOD_SHIFT) != 0;
    Object0& lastObj = objs[objs.size() - 1];


    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        cameraPos += cameraSpeed * cameraFront;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        cameraPos -= cameraSpeed * cameraFront;
    }

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        cameraPos -= cameraSpeed * glm::normalize(glm::cross(cameraFront, cameraUp));
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        cameraPos += cameraSpeed * glm::normalize(glm::cross(cameraFront, cameraUp));
    }

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        cameraPos += cameraSpeed * cameraUp;
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
        cameraPos -= cameraSpeed * cameraUp;
    }

    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
        pause = true;
    }
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_RELEASE) {
        pause = false;
    }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
        glfwTerminate();
        glfwWindowShouldClose(window);
        running = false;
    }

    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) {
   
        GLuint errTexture = LoadTexture("err.png");
        Object0 newErr(
            glm::vec3(10000 * spawnOffSit, 0, 0),glm::vec3(0, 0, 0),1.989 * pow(10, 25),1414,glm::vec4(1.0f, 1.0f, 0.0f, 1.0f)                              
        );
        newErr.textureID = errTexture;  
        objs.push_back(newErr);         
        spawnOffSit *= -1;
        std::cout << objs.size()<<"\n";
    }
    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) {
        cameraPos = glm::vec3(0.0f, 1000.0f, 5000.0f);
    }

    if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !(glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS)) {

        CheckSolarEclipsw = true;
        /*H_or_G_Pressed = true;
        while (true) {
            if (i % 2 == 1 && now) {
                pause = true;
                i++;
                H_or_G_Pressed = false;
                break;
            }
        }*/
        
    }
    if (glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS && !(glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS)) {
        CheckLunerEclipsw = true;
        /*H_or_G_Pressed = true;
        while (true) {
            if (i % 2 == 0 && now) {
                pause = true;
                i++;
                H_or_G_Pressed = false;

                break;
            }
        }*/
    }

    

}
void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    float cameraSpeed = 250000.0f * deltaTime;
    if (yoffset > 0) {
        cameraPos += cameraSpeed * cameraFront;
    }
    else if (yoffset < 0) {
        cameraPos -= cameraSpeed * cameraFront;
    }
}

glm::vec3 sphericalToCartesian(float r, float theta, float phi) {
    float x = r * sin(theta) * cos(phi);
    float y = r * cos(theta);
    float z = r * sin(theta) * sin(phi);
    return glm::vec3(x, y, z);
};
void PrintControls() {
    std::cout << "\n===== Controls =====\n";
    std::cout << "W/S : Move camera forward/backward\n";
    std::cout << "A/D : Move camera left/right\n";
    std::cout << "SPACE / SHIFT : Move camera up/down\n";
    std::cout << "E : Pause / Unpause simulation\n";
    std::cout << "O : Spawn Chaos\n";
    std::cout << "P : Reset camera\n";
    std::cout << "G : Check Solar Eclipse\n";
    std::cout << "H : Check Lunar Eclipse\n";
    std::cout << "Q : Quit\n";
    std::cout << "====================\n\n";
}
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

bool areCollinear(glm::vec3 p1, glm::vec3 p2, glm::vec3 p3) {
    glm::vec3 v1 = p2 - p1;
    glm::vec3 v2 = p3 - p1;

    float crossMag = glm::length(glm::cross(v1, v2));
    float scale = glm::length(v1) * glm::length(v2); 
    float sinT = crossMag / scale;
    return (sinT) < 0.2; 
}
GLuint LoadTexture(const char* filename) {
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    int width, height, nrChannels;
    unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);
    if (data) {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else {
        std::cout << "Failed to load texture: " << filename << std::endl;
    }
    stbi_image_free(data);
    return textureID;
}
///