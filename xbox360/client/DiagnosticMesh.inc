#include <stdio.h>

struct DiagnosticMesh
{
    struct Position { float x, y, z; };
    struct UV { float u, v; };
    struct Corner { unsigned int position, uv; };
    Position positions[64];
    UV uvs[64];
    Corner corners[255];
    unsigned int positionCount, uvCount, cornerCount;
};

// Fixture subset of Wavefront OBJ: positions, UVs and triangular v/vt faces.
static bool LoadDiagnosticMesh(const char* path, DiagnosticMesh& mesh)
{
    char data[2048] = {};
    const WiiFileRead request = { path, 0, data, sizeof(data) - 1 };
    const WiiFileResult result = WiiFileReadAt(request);
    if (result.error || !result.eof || !result.bytesRead)
        return false;

    char* context = NULL;
    for (char* line = strtok_s(data, "\r\n", &context); line;
         line = strtok_s(NULL, "\r\n", &context))
    {
        if (*line == '#')
            continue;

        DiagnosticMesh::Position position;
        DiagnosticMesh::UV uv;
        DiagnosticMesh::Corner face[3];
        char extra;
        if (sscanf_s(line, "v %f %f %f %c", &position.x, &position.y, &position.z,
                     &extra, 1u) == 3 && mesh.positionCount < 64)
            mesh.positions[mesh.positionCount++] = position;
        else if (sscanf_s(line, "vt %f %f %c", &uv.u, &uv.v, &extra, 1u) == 2 && mesh.uvCount < 64)
            mesh.uvs[mesh.uvCount++] = uv;
        else if (sscanf_s(line, "f %u/%u %u/%u %u/%u %c", &face[0].position, &face[0].uv,
                          &face[1].position, &face[1].uv, &face[2].position, &face[2].uv,
                          &extra, 1u) == 6 && mesh.cornerCount + 3 <= 255)
        {
            for (unsigned int i = 0; i < 3; ++i)
            {
                if (!face[i].position || face[i].position > mesh.positionCount
                    || !face[i].uv || face[i].uv > mesh.uvCount)
                    return false;
                mesh.corners[mesh.cornerCount++] = face[i];
            }
        }
        else
            return false;
    }
    return mesh.cornerCount != 0;
}

static void DrawDiagnosticMesh(const DiagnosticMesh& mesh, GXTexObj& texture, float angle)
{
    const float cosine = cosf(angle);
    const float sine = sinf(angle);
    GX_LoadTexObj(&texture, GX_TEXMAP0);
    GX_Begin(GX_TRIANGLES, GX_VTXFMT0, static_cast<GXU16>(mesh.cornerCount));
    for (unsigned int i = 0; i < mesh.cornerCount; ++i)
    {
        const DiagnosticMesh::Corner& corner = mesh.corners[i];
        const DiagnosticMesh::Position& position = mesh.positions[corner.position - 1];
        const DiagnosticMesh::UV& uv = mesh.uvs[corner.uv - 1];
        const float x = position.x * cosine + position.z * sine;
        const float z = position.z * cosine - position.x * sine;
        GX_Position3f32(x, position.y * 0.94f - z * 0.34f,
                        position.y * 0.34f + z * 0.94f - 4.3f);
        GX_TexCoord2f32(uv.u, 1.0f - uv.v);
    }
    GX_End();
}
