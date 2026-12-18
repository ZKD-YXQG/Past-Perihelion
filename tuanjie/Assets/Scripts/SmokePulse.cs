using UnityEngine;

/// <summary>冒烟测试用：做轻微的呼吸缩放（恒星脉动等）。</summary>
public class SmokePulse : MonoBehaviour
{
    public float amplitude = 0.05f;
    public float speed = 1.6f;

    private Vector3 baseScale;

    private void Start()
    {
        baseScale = transform.localScale;
    }

    private void Update()
    {
        var k = 1f + Mathf.Sin(Time.time * speed) * amplitude;
        transform.localScale = baseScale * k;
    }
}
