# Module 11 - Deployment on Kubernetes

## Ringkasan

Repositori ini berisi hasil pengerjaan tutorial Kubernetes untuk Module 11 Advanced Programming. Seluruh bagian wajib dikerjakan di Minikube dengan Docker driver pada Windows. Bonus managed Kubernetes cluster tidak dikerjakan. Resource utama yang diuji adalah `hello-node` dan `spring-petclinic-rest`. Manifest final disiapkan agar bisa langsung di-apply ulang di cluster kosong.

## Setup Environment

Tool yang dipakai:

- Docker Desktop 29.4.2
- `kubectl` v1.34.1
- `minikube` v1.38.1

Perintah awal yang dipakai:

```powershell
minikube start --driver=docker
minikube dashboard --url
kubectl config view --minify
```

Potongan konfigurasi aktif:

```yaml
current-context: minikube
contexts:
- context:
    cluster: minikube
    namespace: default
    user: minikube
  name: minikube
```

Dashboard sempat berjalan melalui proxy lokal dengan URL:

```text
http://127.0.0.1:55730/api/v1/namespaces/kubernetes-dashboard/services/http:kubernetes-dashboard:/proxy/
```

## Hello Minikube

### Deployment `hello-node`

Deployment dibuat dengan image `registry.k8s.io/e2e-test-images/agnhost:2.39`:

```powershell
kubectl create deployment hello-node --image=registry.k8s.io/e2e-test-images/agnhost:2.39 -- /agnhost netexec --http-port=8080
kubectl get deployments
kubectl get pods
kubectl get events --sort-by=.metadata.creationTimestamp
kubectl logs -l app=hello-node
```

Hasil penting yang saya dapat:

```text
NAME         READY   UP-TO-DATE   AVAILABLE   AGE
hello-node   1/1     1            1           14s
```

```text
I0522 14:29:50.550559       1 log.go:195] Started HTTP server on port 8080
I0522 14:29:50.550833       1 log.go:195] Started UDP server on port  8081
```

### Service `hello-node`

Service diekspos sebagai `LoadBalancer`:

```powershell
kubectl expose deployment hello-node --type=LoadBalancer --port=8080
kubectl get services
```

Hasil service:

```text
NAME         TYPE           CLUSTER-IP      EXTERNAL-IP   PORT(S)          AGE
hello-node   LoadBalancer   10.105.149.85   <pending>     8080:32653/TCP   1s
```

Saat memakai proxy lokal untuk mengakses service, saya kirim tiga request HTTP dan ketiganya berhasil:

```text
200
200
200
```

Setelah request dikirim, log container bertambah:

```text
I0522 14:35:56.189261       1 log.go:195] GET /
I0522 14:35:56.213978       1 log.go:195] GET /
I0522 14:35:56.347735       1 log.go:195] GET /
```

### Metrics Server

Addon metrics server diaktifkan dengan:

```powershell
minikube addons enable metrics-server
kubectl get pods,services -n kube-system
kubectl top nodes
kubectl top pods
```

Pada percobaan pertama, `kubectl top` masih mengembalikan `Metrics API not available`. Setelah menunggu sekitar 45 detik, metrics mulai tersedia.

```text
NAME       CPU(cores)   CPU(%)   MEMORY(bytes)   MEMORY(%)
minikube   268m         1%       738Mi           4%
```

```text
NAME                          CPU(cores)   MEMORY(bytes)
hello-node-585ccb7764-ch9kf   1m           7Mi
```

## Refleksi Hello Minikube

### 1. Perbandingan log aplikasi sebelum dan sesudah service diakses

Sebelum service diakses, log `hello-node` hanya menampilkan pesan inisialisasi server HTTP dan UDP. Tidak ada request yang tercatat karena container baru saja hidup dan belum menerima trafik. Setelah service dibuka dan saya mengirim tiga request ke endpoint utama, log langsung bertambah dengan tiga baris `GET /`. Jumlah log memang meningkat setiap kali aplikasi dibuka atau dipanggil lagi. Ini menunjukkan bahwa request dari luar cluster berhasil diteruskan ke pod yang sama. Dari sini terlihat bahwa service berfungsi sebagai jalur akses ke pod, sedangkan catatan request tetap muncul di log aplikasi yang berjalan di dalam container.

### 2. Fungsi opsi `-n kube-system`

Opsi `-n` dipakai untuk memilih namespace yang menjadi target perintah `kubectl`. Saat saya menjalankan perintah tanpa opsi tersebut, `kubectl` memakai namespace aktif dari context, yaitu `default`. Karena deployment dan service yang saya buat berada di `default`, resource itu muncul pada output biasa. Resource milik komponen internal cluster seperti CoreDNS dan metrics server tidak muncul karena mereka berada di namespace `kube-system`. Setelah namespace diganti dengan `-n kube-system`, barulah pod dan service bawaan cluster terlihat. Jadi perbedaan output bukan karena resource hilang, melainkan karena Kubernetes memisahkan object ke dalam namespace yang berbeda.

## Catatan Lanjutan

Bagian rolling update, rollback, recreate strategy, dan manifest final akan ditambahkan setelah seluruh verifikasi deployment Spring Petclinic selesai.
