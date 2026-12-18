using UnityEngine;

// Optional, asset-free scene starter. Attach to an empty GameObject in a NEW scene.
public sealed class SolarOrbitPreview : MonoBehaviour
{
    static readonly string[] Names = { "Mercury", "Venus", "Earth", "Mars", "Jupiter", "Saturn", "Uranus", "Neptune" };
    static readonly float[] Days = { 88f, 224.7f, 365.25f, 687f, 4333f, 10759f, 30687f, 60190f };
    static readonly Color[] Colors = { Color.gray, new Color(1,.75f,.42f), new Color(.22f,.55f,1), new Color(.9f,.36f,.2f), new Color(.83f,.62f,.4f), new Color(.87f,.8f,.55f), Color.cyan, new Color(.17f,.3f,.92f) };

    void Start()
    {
        var sun = Body("Sun", 1.4f, new Color(1f,.77f,.22f), transform.position);
        for (int i = 0; i < Names.Length; i++) {
            float angle = i * 2.39f;
            float radius = 1.8f + i * .95f;
            Vector3 position = transform.position + new Vector3(Mathf.Cos(angle),0,Mathf.Sin(angle)) * radius;
            var planet = Body(Names[i], i == 4 ? .65f : .3f, Colors[i], position);
            var orbit = planet.AddComponent<SmokeOrbit>();
            orbit.center = sun.transform;
            orbit.degreesPerSecond = 14f * Days[2] / Days[i];
            planet.AddComponent<SmokeSpin>();
        }
        var cam = Camera.main;
        if (!cam) cam = new GameObject("Orbit Preview Camera").AddComponent<Camera>();
        cam.transform.position = transform.position + new Vector3(0,13,-12);
        cam.transform.LookAt(transform.position);
        cam.orthographic = true;
        cam.orthographicSize = 10 / Mathf.Min(1, Mathf.Max(.1f,cam.aspect));
        cam.clearFlags = CameraClearFlags.SolidColor;
        cam.backgroundColor = new Color(.015f,.025f,.055f);
        if (!FindObjectOfType<Light>()) {
            var light = new GameObject("Preview Light").AddComponent<Light>();
            light.type = LightType.Directional;
            light.transform.rotation = Quaternion.Euler(55,-35,0);
        }
    }

    GameObject Body(string label,float scale,Color tint,Vector3 position)
    {
        var go = GameObject.CreatePrimitive(PrimitiveType.Sphere);
        go.name = label;
        go.transform.SetParent(transform,true);
        go.transform.position = position;
        go.transform.localScale = Vector3.one * scale;
        var props = new MaterialPropertyBlock();
        props.SetColor("_Color",tint); props.SetColor("_BaseColor",tint);
        go.GetComponent<Renderer>().SetPropertyBlock(props);
        return go;
    }
}
