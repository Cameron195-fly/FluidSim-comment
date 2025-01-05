#include <Shader.h>
#include <fstream>
#include <sstream>
#include <iostream>

namespace Glb {
    // 构造函数,初始化着色器程序ID
    Shader::Shader() {
        mId = 0;
    }

    // 析构函数,删除着色器程序
    Shader::~Shader() {
        if (mId != 0) {
            glDeleteProgram(mId);
        }
    }

    // 从文件构建着色器程序(顶点着色器+片段着色器)
    int32_t Shader::buildFromFile(std::string& vertPath, std::string& fragPath) {
        std::string vertexCode, fragmentCode;
        std::ifstream vertShaderFile, fragShaderFile;
        std::stringstream vShaderStream, fShaderStream;

        // 确保ifstream对象可以抛出异常
        vertShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
        fragShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);

        try {
            // 打开着色器文件
            vertShaderFile.open(vertPath);
            fragShaderFile.open(fragPath);

            // 读取文件内容到流中
            vShaderStream << vertShaderFile.rdbuf();
            fShaderStream << fragShaderFile.rdbuf();

            // 关闭文件
            vertShaderFile.close();
            fragShaderFile.close();

            // 转换流到string
            vertexCode = vShaderStream.str();
            fragmentCode = fShaderStream.str();
        }
        catch (std::ifstream::failure e) {
            std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ" << std::endl;
            return -1;
        }

        const char* vShaderCode = vertexCode.c_str();
        const char* fShaderCode = fragmentCode.c_str();

        // 编译着色器
        GLuint vertex, fragment;
        GLint success;
        GLchar infoLog[512];

        // 编译顶点着色器
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vShaderCode, NULL);
        glCompileShader(vertex);

        // 检查顶点着色器编译错误
        glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(vertex, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
            return -1;
        }

        // 编译片段着色器
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fShaderCode, NULL);
        glCompileShader(fragment);

        // 检查片段着色器编译错误
        glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(fragment, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
            return -1;
        }

        // 创建并链接着色器程序
        mId = glCreateProgram();
        glAttachShader(mId, vertex);
        glAttachShader(mId, fragment);
        glLinkProgram(mId);

        // 检查链接错误
        glGetProgramiv(mId, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(mId, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
            return -1;
        }

        // 删除着色器,它们已经链接到程序中,不再需要了
        glDeleteShader(vertex);
        glDeleteShader(fragment);

        return 0;
    }

    // 从文件构建着色器程序(顶点着色器+几何着色器+片段着色器)
    int32_t Shader::buildFromFile(std::string& vertPath, std::string& fragPath, std::string& geomPath) {
        std::string vertexCode, fragmentCode, geometryCode;
        std::ifstream vertShaderFile, fragShaderFile, geomShaderFile;
        std::stringstream vShaderStream, fShaderStream, gShaderStream;

        // 确保ifstream对象可以抛出异常
        vertShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
        fragShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
        geomShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);

        try {
            // 打开着色器文件
            vertShaderFile.open(vertPath);
            fragShaderFile.open(fragPath);
            geomShaderFile.open(geomPath);

            // 读取文件内容到流中
            vShaderStream << vertShaderFile.rdbuf();
            fShaderStream << fragShaderFile.rdbuf();
            gShaderStream << geomShaderFile.rdbuf();

            // 关闭文件
            vertShaderFile.close();
            fragShaderFile.close();
            geomShaderFile.close();

            // 转换流到string
            vertexCode = vShaderStream.str();
            fragmentCode = fShaderStream.str();
            geometryCode = gShaderStream.str();
        }
        catch (std::ifstream::failure e) {
            std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ" << std::endl;
            return -1;
        }

        const char* vShaderCode = vertexCode.c_str();
        const char* fShaderCode = fragmentCode.c_str();
        const char* gShaderCode = geometryCode.c_str();

        // 编译着色器
        GLuint vertex, fragment, geometry;
        GLint success;
        GLchar infoLog[512];

        // 编译顶点着色器
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vShaderCode, NULL);
        glCompileShader(vertex);
        glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(vertex, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
            return -1;
        }

        // 编译片段着色器
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fShaderCode, NULL);
        glCompileShader(fragment);
        glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(fragment, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
            return -1;
        }

        // 编译几何着色器
        geometry = glCreateShader(GL_GEOMETRY_SHADER);
        glShaderSource(geometry, 1, &gShaderCode, NULL);
        glCompileShader(geometry);
        glGetShaderiv(geometry, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(geometry, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::GEOMETRY::COMPILATION_FAILED\n" << infoLog << std::endl;
            return -1;
        }

        // 创建并链接着色器程序
        mId = glCreateProgram();
        glAttachShader(mId, vertex);
        glAttachShader(mId, fragment);
        glAttachShader(mId, geometry);
        glLinkProgram(mId);

        // 检查链接错误
        glGetProgramiv(mId, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(mId, 512, NULL, infoLog);
            std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
            return -1;
        }

        // 删除着色器,它们已经链接到程序中,不再需要了
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        glDeleteShader(geometry);

        return 0;
    }

    // 使用着色器程序
    void Shader::use() {
        glUseProgram(mId);
    }

    // 取消使用着色器程序
    void Shader::unUse() {
        glUseProgram(0);
    }

    // 获取着色器程序ID
    GLuint Shader::getId() {
        return mId;
    }

    // 设置布尔类型的uniform变量
    void Shader::setBool(const std::string& name, bool value) {
        glUniform1i(glGetUniformLocation(mId, name.c_str()), (int)value);
    }

    // 设置整数类型的uniform变量
    void Shader::setInt(const std::string& name, int value) {
        glUniform1i(glGetUniformLocation(mId, name.c_str()), value);
    }

    // 设置浮点类型的uniform变量
    void Shader::setFloat(const std::string& name, float value) {
        glUniform1f(glGetUniformLocation(mId, name.c_str()), value);
    }

    // 设置vec2类型的uniform变量
    void Shader::setVec2(const std::string& name, const glm::vec2& value) {
        glUniform2fv(glGetUniformLocation(mId, name.c_str()), 1, &value[0]);
    }

    void Shader::setVec2(const std::string& name, float x, float y) {
        glUniform2f(glGetUniformLocation(mId, name.c_str()), x, y);
    }

    // 设置vec3类型的uniform变量
    void Shader::setVec3(const std::string& name, const glm::vec3& value) {
        glUniform3fv(glGetUniformLocation(mId, name.c_str()), 1, &value[0]);
    }

    void Shader::setVec3(const std::string& name, float x, float y, float z) {
        glUniform3f(glGetUniformLocation(mId, name.c_str()), x, y, z);
    }

    // 设置vec4类型的uniform变量
    void Shader::setVec4(const std::string& name, const glm::vec4& value) {
        glUniform4fv(glGetUniformLocation(mId, name.c_str()), 1, &value[0]);
    }

    void Shader::setVec4(const std::string& name, float x, float y, float z, float w) {
        glUniform4f(glGetUniformLocation(mId, name.c_str()), x, y, z, w);
    }

    // 设置mat2类型的uniform变量
    void Shader::setMat2(const std::string& name, const glm::mat2& mat) {
        glUniformMatrix2fv(glGetUniformLocation(mId, name.c_str()), 1, GL_FALSE, &mat[0][0]);
    }

    // 设置mat3类型的uniform变量
    void Shader::setMat3(const std::string& name, const glm::mat3& mat) {
        glUniformMatrix3fv(glGetUniformLocation(mId, name.c_str()), 1, GL_FALSE, &mat[0][0]);
    }

    // 设置mat4类型的uniform变量
    void Shader::setMat4(const std::string& name, const glm::mat4& mat) {
        glUniformMatrix4fv(glGetUniformLocation(mId, name.c_str()), 1, GL_FALSE, &mat[0][0]);
    }
}


