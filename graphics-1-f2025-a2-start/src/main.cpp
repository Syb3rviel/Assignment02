#include "Window.h"
#include "Shader.h"
#include "raymath.h"
#include <imgui/imgui.h>
#include <cstddef>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <array>

// 4 lines in 1 square -- each line has 2 vertices, therefore 8 array elements because 4 lines * 2 vertices per line = 8
// Hint: if 1 square is 8 vertices, and Assignment 2 requires you to render 8 squares, then 8 squares * 8 vertices per square = 64 vertices;
// (Consider reserving 64 vertices worth of space if you'd like to fit all your positions in a single vertex array)

static const int line_vertex_count = 8;
static const int total_square_count = 8;
static const int total_vertices = line_vertex_count * total_square_count;

static const Vector2 line_vertex_positions[line_vertex_count]
{
    { -1.0f,  -1.0f },   // bottom-left
    {  1.0f,  -1.0f },   // bottom-right

    {  1.0f, -1.0f },   // bottom-right
    {  1.0f,  1.0f },   // top-right

    {   1.0f,  1.0f },   // top-right
    {  -1.0f,  1.0f },   // top-left

    { -1.0f,   1.0f },   // top-left
    { -1.0f,  -1.0f }    // bottom-left
};

void vertexLoop(Vector2 prev[8], Vector2 current[8])
{
    current[0] = Vector2Lerp(prev[0], prev[1], 0.5f);
    current[1] = Vector2Lerp(prev[2], prev[3], 0.5f);
    current[2] = Vector2Lerp(prev[2], prev[3], 0.5f);
    current[3] = Vector2Lerp(prev[4], prev[5], 0.5f);
    current[4] = Vector2Lerp(prev[4], prev[5], 0.5f);
    current[5] = Vector2Lerp(prev[6], prev[7], 0.5f);
    current[6] = Vector2Lerp(prev[6], prev[7], 0.5f);
    current[7] = Vector2Lerp(prev[0], prev[1], 0.5f);
    //have a hard time returning these values so lets change them instead
    //just need both to get brought through then
}

int main()
{
    //now to figure out a loop that works to generate all of the vector2 vertices
    Vector2 all_vertices[total_vertices];

    //our vectors needed for this transaction
    Vector2 curr[8];
    Vector2 prev[8];

    //we need our initial sqaure - we also need to copy this into all vertices too
    for (int i = 0; i < line_vertex_count; i++)
    {
        prev[i] = line_vertex_positions[i];
        all_vertices[i] = prev[i];
    }

    for (int j = 1; j < total_square_count; j++)
    {
        //do this per square instead of per vertice

        vertexLoop(prev, curr);

        for (int i = 0; i < line_vertex_count; i++)
        {
            all_vertices[j * 8 + i] = curr[i];
            //i needed a way to be able to keep track of where they all kind of are within the big array
            //and their spots, so using a square count kind of helps
        }

        for (int i = 0; i < line_vertex_count; i++)
        {
            prev[i] = curr[i];
            //didnt know if it would work within the last for loop so thought id just make
            //a seperate one just in case
        }
    }
    

    CreateWindow(800, 800, "Graphics 1");
    
    // Hint: The a1_triangle shaders handle vertex position AND vertex colour.
    // Vertex colour is needed in order to receive full marks on this assignment!
    GLuint a2_lines_vert = CreateShader(GL_VERTEX_SHADER, "./assets/shaders/a2_lines.vert");
    GLuint a2_lines_frag = CreateShader(GL_FRAGMENT_SHADER, "./assets/shaders/a2_lines.frag");
    GLuint a2_lines_shader = CreateProgram(a2_lines_vert, a2_lines_frag);

    GLuint vbo_line_positions;
    glGenBuffers(1, &vbo_line_positions);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_line_positions);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Vector2) * 64, nullptr, GL_STATIC_DRAW); //trying to learn subdata for this
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(line_vertex_positions), line_vertex_positions);

    //lets for loop this too i guess
    for (int j = 1; j < total_square_count; j++) //we already start on the second square instead of the initial
    {
        //lets get the needed information for current
        for (int i = 0; i < line_vertex_count; i++)
        {
            curr[i] = all_vertices[j * 8 + i];
        }
        glBufferSubData(GL_ARRAY_BUFFER, j * sizeof(Vector2) * line_vertex_count, sizeof(curr), curr);
        //originally i just kept overwriting the same vertex areas or whtever
        //this seems to work better and makes somewhat sense
    }
    // // Comment/uncomment to see 1st square vs 2nd square.
    // Your job is to automate the generation of squares so all 8 squares are rendered at once!

    GLuint vao_line;
    glGenVertexArrays(1, &vao_line);
    glBindVertexArray(vao_line);

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_line_positions);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vector2), 0);

    glBindVertexArray(GL_NONE);
    glBindBuffer(GL_ARRAY_BUFFER, GL_NONE);

    GLint u_color = glGetUniformLocation(a2_lines_shader, "u_color");
    GLint u_mvp = glGetUniformLocation(a2_lines_shader, "u_mvp");

    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_ESCAPE))
            SetWindowShouldClose(true);

        // Note: change MatrixOrtho's left/right/bottom/top values to modify the extents of your screen!
        Matrix proj = MatrixOrtho(-1.0f, 1.0f, -1.0f, 1.0f, 0.01f, 100.0f);
        Matrix view = MatrixLookAt({ 0.0f, 0.0f, 10.0f }, { 0.0f, 0.0f, 0.0f }, Vector3UnitY);
        Matrix world = MatrixIdentity();
        Matrix mvp = world * view * proj;

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(a2_lines_shader);
        glBindVertexArray(vao_line);
        glLineWidth(5.0f);

        glUniformMatrix4fv(u_mvp, 1, GL_FALSE, MatrixToFloat(mvp));
        //glUniform3f(u_color, 1.0f, 0.0f, 0.0f);
        //glDrawArrays(GL_LINES, 0, line_vertex_count);

        //this i can change the colour but should implement in a loop per vertice instead
        //glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        //glUniform3f(u_color, 0.0f, 1.0f, 0.0f);

        int colInd = 0;

        for(int j = 0; j < total_square_count; j++)
        {
            for (int i = 0; i < line_vertex_count; i++)
            {
                glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                //do red, green, blue and white 
                switch (colInd)
                {
                case 0:
                    //red
                    glUniform3f(u_color, 1.0f, 0.0f, 0.0f);
                    break;

                case 1:
                    //blue
                    glUniform3f(u_color, 0.0f, 0.0f, 1.0f);
                    break;

                case 2:
                    //green
                    glUniform3f(u_color, 0.0f, 1.0f, 0.0f);
                    break;

                case 3:
                    //white
                    glUniform3f(u_color, 1.0f, 1.0f, 1.0f);
                    break;
                }

                glDrawArrays(GL_LINES, (j * 8) + i, line_vertex_count);

                colInd = (colInd + 1) %4;
                i++;
            }
        }

        //with total vertices i only need to call it the one time
        //glDrawArrays(GL_LINES, 0, total_vertices);   // Draw first square
        //glDrawArrays(GL_LINES, 8, 8);   // Draw second square (offset by 8 vertices)

        BeginGui();
        //ImGui::ShowDemoWindow(nullptr);
        EndGui();

        Loop();
    }

    glDeleteVertexArrays(1, &vao_line);
    glDeleteBuffers(1, &vbo_line_positions);
    glDeleteProgram(a2_lines_shader);
    glDeleteShader(a2_lines_frag);
    glDeleteShader(a2_lines_vert);

    DestroyWindow();
    return 0;
}
