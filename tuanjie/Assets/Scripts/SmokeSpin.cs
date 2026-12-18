using UnityEngine;

/// <summary>冒烟测试用：让挂载的物体自转，方便一眼看出渲染循环在跑。</summary>
public class SmokeSpin : MonoBehaviour
{
    public Vector3 axis = Vector3.up;
    public float degreesPerSecond = 12f;

    private void Update()
    {
        transform.Rotate(axis, degreesPerSecond * Time.deltaTime, Space.Self);
    }
}
