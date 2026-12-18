using UnityEngine;

/// <summary>冒烟测试用：绕父节点做圆周运动。</summary>
public class SmokeOrbit : MonoBehaviour
{
    public Transform center;
    public Vector3 axis = Vector3.up;
    public float degreesPerSecond = 8f;

    private void Update()
    {
        if (center == null)
        {
            return;
        }

        transform.RotateAround(center.position, axis, degreesPerSecond * Time.deltaTime);
    }
}
